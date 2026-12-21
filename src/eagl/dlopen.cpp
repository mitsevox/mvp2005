#include "eagl/dlopen.h"
#include "eagl/printmessage.h"

#include <string.h>

using namespace EAGL;
using namespace EAGLInternal;
using namespace EAGL::Loader;

// The loader starts with no exported addresses or registered object types.
SymbolPool DynamicLoader::gSymbolPool;
ConstructorPool DynamicLoader::gConsPool;
RuntimeAllocConstructorPool DynamicLoader::gRuntimeAllocConsPool;

namespace EAGL {
namespace Loader {
extern OpenObject* gOpenObjects;
} // namespace Loader
} // namespace EAGL

// Opens loaded data and resolves its addresses.
DynamicLoader::DynamicLoader(void* data, unsigned int length, SearchCallback search)
    : handle(0), nDestructors(0), destructors(0), RuntimeAllocDestructors(0),
      mpData((char*)data), mDataLen(length), mpReloc(0), mSearchCallback(search),
      mNumPatchAddresses(0), mMaxPatchAddresses(0), mpPatchAddresses32(0), mIsResolved(false) {
    Initialize(search);
    Resolve();
    DoVersionCheck();
}

// Opens data with a caller-supplied relocation area and optional deferred resolution.
DynamicLoader::DynamicLoader(void* data, unsigned int length, void* reloc, bool deferResolve,
                             SearchCallback search)
    : handle(0), nDestructors(0), destructors(0), RuntimeAllocDestructors(0),
      mpData((char*)data), mDataLen(length), mpReloc((char*)reloc), mSearchCallback(search),
      mNumPatchAddresses(0), mMaxPatchAddresses(0), mpPatchAddresses32(0), mIsResolved(false) {
    Initialize(search);
    if (!deferResolve)
        Resolve();
    DoVersionCheck();
}

// Constructs registered internal symbols and remembers their destruction order.
void DynamicLoader::RunConstructors() {
    int constructorCount = 0;
    const int count = GetSymbolCount();
    for (int i = 0; i < count; ++i) {
        Symbol symbol = GetSymbol(i);
        if (symbol.isInternalRef && gConsPool.FindConstructor(symbol.type) != 0) {
            ++constructorCount;
        }
    }

    if (constructorCount > 0) {
        destructors = (DestructorEntry*)EAGLMalloc(constructorCount * sizeof(*destructors), "EAGL::dynamic destructor list");
        constructorCount = 0;
        for (int i = 0; i < count; ++i) {
            Symbol symbol = GetSymbol(i);
            if (symbol.isInternalRef) {
                ConstructorPool::Constructor constructor = gConsPool.FindConstructor(symbol.type);
                if (constructor != 0) {
                    ConstructorPool::Destructor destructor = gConsPool.FindDestructor(symbol.type);
                    constructor(symbol.data, this, symbol.name);
                    destructors[constructorCount].destructor = destructor;
                    destructors[constructorCount].data = symbol.data;
                    ++constructorCount;
                }
            }
        }
    }
    nDestructors = constructorCount;
}

// The retail loader accepts the object version without a check.
bool DynamicLoader::DoVersionCheck() {
    return true;
}

// Releases the object, its destructor lists, and the address patch table.
DynamicLoader::~DynamicLoader() {
    Release();
    RunDestructors();
    if (mpPatchAddresses32 != 0)
        EAGLFree(mpPatchAddresses32, mMaxPatchAddresses);
    mpPatchAddresses32 = 0;
}

// Unlinks the open object and releases its symbol tables.
void DynamicLoader::Release() {
    OpenObject* object = (OpenObject*)handle;
    if (object != 0) {
        if (object->previous != 0)
            object->previous->next = object->next;
        else
            gOpenObjects = object->next;
        if (object->next != 0)
            object->next->previous = object->previous;
        if (object->hashLinks != 0)
            EAGLFree(object->hashLinks, object->symbolCount * sizeof(*object->hashLinks));
        if (object->externalAddresses != 0)
            EAGLFree(object->externalAddresses, object->symbolCount * sizeof(*object->externalAddresses));
        EAGLFree(object, sizeof(*object));
        handle = 0;
    }
    mIsResolved = false;
}

// Runs the saved destructors and frees their records.
void DynamicLoader::RunDestructors() {
    if (destructors != 0) {
        for (int i = nDestructors - 1; i >= 0; --i)
            destructors[i].destructor(destructors[i].data);
        EAGLFree(destructors, nDestructors * sizeof(*destructors));
        destructors = 0;
    }
    RuntimeAllocDestructorEntry* entry = RuntimeAllocDestructors;
    while (entry != 0) {
        RuntimeAllocDestructorEntry* next = entry->next;
        entry->destructor(entry->data, entry->count);
        EAGLFree(entry, sizeof(*entry));
        entry = next;
    }
    RuntimeAllocDestructors = 0;
}

// Counts the symbols in the open object.
int DynamicLoader::GetSymbolCount() const {
    const OpenObject* object = (const OpenObject*)handle;
    if (object == 0)
        return 0;
    return object->symbolCount;
}

// Describes one symbol. A type name follows the symbol's name when a 0x7F byte marks it;
// without the mark the type is the empty string that ends the name.
DynamicLoader::Symbol DynamicLoader::GetSymbol(int index) const {
    const OpenObject* object = (const OpenObject*)handle;
    Symbol symbol;
    symbol.name = 0;
    symbol.data = 0;
    if (object == 0)
        return symbol;

    const OpenObject::SymbolEntry* symbols = object->symbols;
    if (index < 0 || index >= object->symbolCount)
        return symbol;

    symbol.name = object->strings + symbols[index].nameOffset;
    const char* end = object->strings + symbols[index].nameOffset + strlen(symbol.name);
    symbol.type = end + 1;
    if (*symbol.type == 0x7F)
        symbol.type++;
    else
        symbol.type = end;

    symbol.isInternalRef = symbols[index].other < OpenObject::kSymbolFirstExternal ||
                           symbols[index].other > OpenObject::kSymbolLastExternal;

    int section = symbols[index].sectionIndex;
    if (symbols[index].other == OpenObject::kSymbolAbsolute)
        symbol.data = (void*)symbols[index].address;
    else if (section > 0 && section < object->header->sectionCount)
        symbol.data = object->sections[section].data + symbols[index].address;
    return symbol;
}

// Finds the address of the symbol with this name and type, then asks the search callback.
bool DynamicLoader::GetAddr(const char* type, const char* name, void*& result) const {
    result = 0;
    const OpenObject* object = (const OpenObject*)handle;
    if (object == 0)
        return false;

    const OpenObject::SymbolEntry* symbols = object->symbols;
    const char* p = name;
    unsigned int hash = 0;
    while (*p != 0) {
        hash = (hash << 4) + *p++;
        unsigned int high = hash & 0xF0000000;
        if (high != 0) {
            hash ^= high >> 24;
        }
        hash &= ~high;
    }

    int i = object->hashBuckets[(unsigned char)hash];
    while (i != -1) {
        if ((unsigned int)i > (unsigned int)object->symbolCount) {
            PrintMessage(0,
                         "DynamicLoader::GetAddr() -- INTERNAL ERROR: Bad i value %d (chain size %d)!\n",
                         i, object->symbolCount);
        } else {
            const char* entryName = object->strings + symbols[i].nameOffset;
            const char* end = entryName + strlen(name);
            const char* entryType = end + 2;
            if (end[1] != 0x7F)
                entryType = end;
            if (strcmp(name, entryName) == 0 && strcmp(type, entryType) == 0) {
                int section = symbols[i].sectionIndex;
                if (symbols[i].other == OpenObject::kSymbolAbsolute) {
                    result = (void*)symbols[i].address;
                    return true;
                }
                if (section > 0 && section < object->header->sectionCount) {
                    result = object->sections[section].data + symbols[i].address;
                    return true;
                }
            }
        }
        i = object->hashLinks[i];
    }

    if (mSearchCallback != 0) {
        bool found = false;
        result = mSearchCallback(name, found);
        if (found)
            return true;
    }
    return false;
}

// Continues a symbol-table search from the caller's cursor.
bool DynamicLoader::GetNextSymbol(const char* type, int& index, Symbol& result) const {
    for (;; ++index) {
        const OpenObject* object = (const OpenObject*)handle;
        int count = object != 0 ? object->symbolCount : 0;
        if (index >= count)
            break;
        Symbol symbol = GetSymbol(index);
        if (strcmp(type, symbol.type) == 0) {
            result = symbol;
            ++index;
            return true;
        }
    }
    return false;
}

// Returns the next address of the requested type, leaving the output untouched on a miss.
bool DynamicLoader::GetNextAddr(const char* type, int& index, void*& result) const {
    Symbol found;
    if (GetNextSymbol(type, index, found)) {
        result = found.data;
        return true;
    }
    return false;
}

// Gives loaded rendering data a name for a game or library address.
char* DynamicLoader::AddSymbol(const char* name, void* address) {
    return gSymbolPool.AddSymbol(name, address);
}

// Removes an address from the shared set of exports.
void DynamicLoader::RemoveSymbol(const char* name) {
    gSymbolPool.RemoveSymbol(name);
}

// Resolves a shared name and tells the caller whether the pool contained it.
void* DynamicLoader::SearchSymbol(const char* name, bool& found) {
    return gSymbolPool.Search(name, found);
}

// Looks up an exported symbol in one loaded object and resolves its address within its section.
void* dlsym(void* handle, const char* name) {
    const OpenObject* object = (const OpenObject*)handle;
    const OpenObject::SymbolEntry* symbols = object->symbols;
    const char* p = name;
    unsigned int hash = 0;
    while (*p != 0) {
        hash = (hash << 4) + *p++;
        unsigned int high = hash & 0xF0000000;
        if (high != 0) {
            hash ^= high >> 24;
        }
        hash &= ~high;
    }

    int index = object->hashBuckets[(unsigned char)hash];
    while (index != -1) {
        if ((unsigned int)index > (unsigned int)object->symbolCount) {
            EAGL::PrintMessage(0, "dlsym: Internal error. Bad j value %d (chain size %d)!\n",
                               index, object->symbolCount);
        }
        if (object->externalAddresses[index] != 0) {
            const char* entryName = object->strings + symbols[index].nameOffset;
            if (strcmp(name, entryName) == 0) {
                const OpenObject::SymbolEntry* entry = &symbols[index];
                int section = entry->sectionIndex;
                if (section > 0 && section < object->header->sectionCount) {
                    return object->sections[section].data + entry->address;
                }
            }
        }
        index = object->hashLinks[index];
    }
    return 0;
}
