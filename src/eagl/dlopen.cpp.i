# 1 "src/eagl/dlopen.cpp"
# 1 "src/eagl/dlopen.h" 1



# 1 "src/eagl/conspool.h" 1



# 1 "src/eagl/sympool.h" 1
 
 
 
 
 



# 1 "src/eagl/base.h" 1
 
 
 
 
 



 
 


namespace EAGL {

 
class VerbosityControl {
public:
    int mBaseVerbosity;         
    int mDefaultBaseVerbosity;  
    int mInitialized;           

    static const int sUninitializedVerbosity;

     
    VerbosityControl(int defaultBaseVerbosity)
        : mBaseVerbosity(defaultBaseVerbosity), mDefaultBaseVerbosity(defaultBaseVerbosity), mInitialized(1) {
    }
};

 
struct Colour {
    unsigned int c;  

     
    Colour(unsigned int a) : c(a) {}
};

}  

namespace EAGLInternal {

 
 
extern void* (*EAGLMalloc)(unsigned int size, const char* msg);
extern void (*EAGLFree)(void* ptr, unsigned int size);

}  


# 9 "src/eagl/sympool.h" 2


namespace EAGL {

 
struct SymbolEntry {
    void* Address;  
};

 
struct FunctionEntry {
    void (*Address)();  
    FunctionEntry* Prev;  
    FunctionEntry* Next;  

     
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
};

 
class SymbolPool {
public:
    typedef unsigned int Position;  

    unsigned int mTableSize;         
    unsigned int mTableLength;       
    SymbolEntry** mpSymbolTable;     
    unsigned int mSymbolTableCRC32;  
    FunctionEntry* mpFunctions;      

     
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    SymbolPool();
    ~SymbolPool();
    void Insert(const char* name, void* entry);
    void RemoveSymbol(const char* name);
    void* Search(const char* name, bool& found);
    void FreeMemory();
    char* AddSymbol(const char* name, void* address);
    void Empty();
};

 
extern unsigned int gSymbolPoolInitialLength;

}  


# 4 "src/eagl/conspool.h" 2


namespace EAGL {

class DynamicLoader;

 
struct ConstructorPool {
    typedef void (*Constructor)(void*, DynamicLoader*, const char*);
    typedef void (*Destructor)(void*);

    SymbolPool conspool;
    SymbolPool despool;

    ~ConstructorPool();
    void RemoveType(const char* type);
    void AddType(const char* type, Constructor constructor, Destructor destructor);
    Constructor FindConstructor(const char* type);
    Destructor FindDestructor(const char* type);
    void FreeMemory();
};

 
struct RuntimeAllocConstructorPool {
    typedef void* (*Constructor)(const char*, DynamicLoader*, int&, bool&, const char*);
    typedef void (*Destructor)(void*, int);

    SymbolPool conspool;
    SymbolPool despool;

    ~RuntimeAllocConstructorPool();
    void RemoveType(const char* type);
    void AddType(const char* type, Constructor constructor, Destructor destructor);
    Constructor FindConstructor(const char* type);
    Destructor FindDestructor(const char* type);
    void FreeMemory();
};

}  


# 4 "src/eagl/dlopen.h" 2


namespace EAGL {

 
class DynamicLoader {
public:
     
    struct DestructorEntry {
        void (*destructor)(void*);
        void* data;
    };

     
    struct RuntimeAllocDestructorEntry {
        void (*destructor)(void*, int);
        void* data;
        int count;
        RuntimeAllocDestructorEntry* next;

        RuntimeAllocDestructorEntry(void (*destructor)(void*, int), void* data, int count)
            : destructor(destructor), data(data), count(count), next(0) {}

        static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    };

    struct Symbol {
        const char* name;
        const char* type;
        void* data;
        bool isInternalRef;

         
        Symbol() : name(0), data(0) {}
    };

    typedef void* (*SearchCallback)(const char*, bool&);

    void* handle;
    int nDestructors;
    DestructorEntry* destructors;
    RuntimeAllocDestructorEntry* RuntimeAllocDestructors;
    char* mpData;
    unsigned int mDataLen;
    char* mpReloc;
    SearchCallback mSearchCallback;
    int mNumPatchAddresses;
    int mMaxPatchAddresses;
    unsigned int** mpPatchAddresses32;
    bool mIsResolved;

    static const int kDefaultMaxPatchAddresses;
    static bool VersionCheck;
    static SymbolPool gSymbolPool;
    static ConstructorPool gConsPool;
    static RuntimeAllocConstructorPool gRuntimeAllocConsPool;
    static const char ModelType[];
    static const char BBoxType[];
    static const char TARType[];
    static const char ShapeType[];
    static const char AnimBankType[];
    static const char BoneType[];
    static const char SkeletonType[];
    static const char MorphType[];
    static const char VersionType[];
    static const char AnimClipSetType[];
    static const char AnimIdType[];
    static const char PosePaletteBankType[];

    DynamicLoader(void* data, unsigned int length, SearchCallback search);
    DynamicLoader(void* data, unsigned int length, void* reloc, bool deferResolve, SearchCallback search);
    ~DynamicLoader();
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void Initialize(SearchCallback search);
    bool DoVersionCheck();
    void Resolve();
    void Release();
    void RunConstructors();
    void RunDestructors();
    int GetSymbolCount() const;
    Symbol GetSymbol(int index) const;
    bool GetNextSymbol(const char* type, int& index, Symbol& result) const;
    bool GetNextAddr(const char* type, int& index, void*& result) const;
    bool GetAddr(const char* type, const char* name, void*& result) const;

    static char* AddSymbol(const char* name, void* address);
    static void RemoveSymbol(const char* name);
    static void* SearchSymbol(const char* name, bool& found);
};

namespace Loader {

 
struct OpenObject {
     
     
    enum SymbolKind {
        kSymbolAbsolute = 1,
        kSymbolFromObject = 2,     
        kSymbolFromCallback = 3,   
        kSymbolFromPool = 4,       
        kSymbolRuntimeAlloc = 5    
    };

     
    struct SymbolEntry {
        unsigned int nameOffset;
        unsigned int address;
        unsigned int size;
        unsigned char info;
        unsigned char other;  
        unsigned short sectionIndex;
    };

     
    struct Section {
        unsigned int nameOffset;
        unsigned int type;
        unsigned int flags;
        unsigned int address;
        char* data;
        int size;
        char* link;
        char* info;
        unsigned int alignment;
        unsigned int entrySize;
    };

     
    struct Relocation {
        unsigned int offset;
        unsigned int info;
    };

     
    struct Header {
        unsigned char identity[16];
        unsigned short type;
        unsigned short machine;
        unsigned int version;
        unsigned int entry;
        unsigned int programHeaderOffset;
        unsigned int sectionHeaderOffset;
        unsigned int flags;
        unsigned short headerSize;
        unsigned short programHeaderSize;
        unsigned short programHeaderCount;
        unsigned short sectionHeaderSize;
        unsigned short sectionCount;
        unsigned short sectionNamesIndex;
    };

    OpenObject* next;
    OpenObject* previous;
    char* strings;
    bool isResolved;
    int symbolCount;
    SymbolEntry* symbols;
    Section* sections;
    Header* header;
    int hashBuckets[256];
    int* hashLinks;
    bool* isDefined;  
    DynamicLoader* loader;
    DynamicLoader::SearchCallback searchCallback;
};

}  

void SymbolInit();

}  


# 1 "src/eagl/dlopen.cpp" 2

# 1 "src/eagl/printmessage.h" 1



namespace EAGL {

 
extern int gPrintVerboseness;

 
int PrintMessage(int verbosity, const char* format, ...);
void SetPrintMessageVerbosity(int verbosity);

}  

 










# 2 "src/eagl/dlopen.cpp" 2


# 1 "include/libc/string.h" 1
 



# 1 "include/libc/stddef.h" 1
 





typedef unsigned int size_t;






# 5 "include/libc/string.h" 2



extern "C" {


void *memcpy(void *dest, const void *src, size_t num);
void *memmove(void *dest, const void *src, size_t num);
void *memset(void *dest, int ch, size_t count);
int memcmp(const void *ptr1, const void *ptr2, size_t num);

size_t strlen(const char *s);
char *strcpy(char *dest, const char *src);

char *strcat(char *dest, const char *src);

char *strncpy(char *dest, const char *src, size_t num);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
char *strncat(char *dest, const char *src, size_t n);
char *strchr(const char *str, int c);

char *strstr(const char *str, const char *substr);



}



# 4 "src/eagl/dlopen.cpp" 2


using namespace EAGL;
using namespace EAGLInternal;
using namespace EAGL::Loader;

 
SymbolPool DynamicLoader::gSymbolPool;
ConstructorPool DynamicLoader::gConsPool;
RuntimeAllocConstructorPool DynamicLoader::gRuntimeAllocConsPool;

namespace EAGL {
namespace Loader {
extern OpenObject* gOpenObjects;
}  
}  

 
enum SectionType {
    SHT_NULL = 0,
    SHT_PROGBITS = 1,
    SHT_SYMTAB = 2,
    SHT_STRTAB = 3,
    SHT_RELA = 4,
    SHT_HASH = 5,
    SHT_DYNAMIC = 6,
    SHT_NOBITS = 8,
    SHT_REL = 9,
    SHT_SHLIB = 10,
    SHT_DYNSYM = 11,
    SHT_MIPS_DEBUG = 0x70000005,
    SHT_MIPS_REGINFO = 0x70000006,
    SHT_DVP_OVERLAY_TABLE = 0x7FFFF420,
    SHT_DVP_OVERLAY = 0x7FFFF421
};

 
enum SymbolType {
    STT_NOTYPE = 0,
    STT_OBJECT = 1,
    STT_FUNC = 2,
    STT_SECTION = 3
};

 
enum RelocationType {
    R_MIPS_NONE = 0,
    R_MIPS_16 = 1,
    R_MIPS_32 = 2,
    R_MIPS_REL32 = 3,
    R_MIPS_26 = 4,
    R_MIPS_HI16 = 5,
    R_MIPS_LO16 = 6,
    R_MIPS_GPREL16 = 7,
    R_MIPS_LITERAL = 8,
    R_MIPS_GOT16 = 9,
    R_MIPS_PC16 = 10,
    R_MIPS_CALL16 = 11,
    R_MIPS_GPREL32 = 12,
    R_MIPS_UNUSED1 = 13,
    R_MIPS_UNUSED2 = 14,
    R_MIPS_UNUSED3 = 15
};

 
 
static const char kRuntimeAlloc[] = "RUNTIME_ALLOC::";

void* dlsym(void* handle, const char* name);

 
static inline unsigned short SwapShort(unsigned short value) {
    return (value << 8) | (value >> 8);
}

static inline unsigned int SwapLong(unsigned int value) {
    return SwapShort(value >> 16) | (SwapShort(value) << 16);
}

 
static inline unsigned int HashName(const char* name) {
    unsigned int hash = 0;
    while (*name != 0) {
        hash = (hash << 4) + *name++;
        unsigned int high = hash & 0xF0000000;
        if (high != 0)
            hash ^= high >> 24;
        hash &= ~high;
    }
    return hash;
}

 
 
static inline char* GetData(DynamicLoader* loader, unsigned int offset) {
    if (offset < loader->mDataLen)
        return loader->mpData + offset;
    if (loader->mpReloc != 0)
        return loader->mpReloc + (offset - loader->mDataLen);
     
    if (offset > loader->mDataLen)
        return 0;
    return loader->mpData + offset;
}

 
DynamicLoader::DynamicLoader(void* data, unsigned int length, SearchCallback search)
    : handle(0), nDestructors(0), destructors(0), RuntimeAllocDestructors(0),
      mpData((char*)data), mDataLen(length), mpReloc(0), mSearchCallback(search),
      mNumPatchAddresses(0), mMaxPatchAddresses(0), mpPatchAddresses32(0), mIsResolved(false) {
    Initialize(search);
    Resolve();
    DoVersionCheck();
}

 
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

 
 
 
 
void DynamicLoader::Resolve() {
    OpenObject* object = (OpenObject*)handle;
    if (object != 0 && !object->isResolved) {
        object->isResolved = true;
        OpenObject::Header* header = object->header;
        bool failed = false;
        OpenObject::Section* sections = object->sections;
        const int kMaxUnresolved = 32;
        const char* unresolved[kMaxUnresolved];
        int unresolvedCount = 0;
        for (int i = 0; i < header->sectionCount; ++i) {
            if (sections[i].type == SHT_REL) {
                int count = sections[i].size / (int)sizeof(OpenObject::Relocation);
                char* base = sections[i].info;
                OpenObject::Relocation* relocation = (OpenObject::Relocation*)sections[i].data;
                OpenObject::SymbolEntry* symbols = (OpenObject::SymbolEntry*)sections[i].link;
                while (count-- != 0) {
                    unsigned int value = 0;
                    relocation->offset = SwapLong(relocation->offset);
                    relocation->info = SwapLong(relocation->info);
                    OpenObject::SymbolEntry* entry = &symbols[relocation->info >> 8];
                again:
                    switch (entry->info & 0xF) {
                    case STT_NOTYPE:
                    case STT_OBJECT:
                    case STT_FUNC:
                    case STT_SECTION: {
                        int section = entry->sectionIndex;
                        if (section > 0 && section < header->sectionCount) {
                            value = (unsigned int)sections[section].data;
                        } else {
                            for (OpenObject* other = gOpenObjects; other != 0; other = other->next) {
                                if (other != object) {
                                    void* address = dlsym(other, object->strings + entry->nameOffset);
                                    if (address != 0) {
                                        entry->sectionIndex = 1;
                                        entry->address = (char*)address - sections[entry->sectionIndex].data;
                                        entry->other = OpenObject::kSymbolFromObject;
                                        goto again;
                                    }
                                }
                            }
                            if (object->searchCallback != 0) {
                                bool found;
                                void* address = object->searchCallback(object->strings + entry->nameOffset, found);
                                if (found) {
                                    entry->sectionIndex = 1;
                                    entry->address = (char*)address - sections[entry->sectionIndex].data;
                                    entry->other = OpenObject::kSymbolFromCallback;
                                    goto again;
                                }
                            }
                            bool found;
                            void* address = gSymbolPool.Search(object->strings + entry->nameOffset, found);
                            if (found) {
                                entry->sectionIndex = 1;
                                entry->address = (char*)address - sections[entry->sectionIndex].data;
                                entry->other = OpenObject::kSymbolFromPool;
                                goto again;
                            }

                            Symbol symbol;
                            symbol.name = object->strings + entry->nameOffset;
                            const char* end = object->strings + entry->nameOffset + strlen(symbol.name);
                            symbol.type = end + 1;
                            if (*symbol.type == 0x7F)
                                symbol.type++;
                            else
                                symbol.type = end;

                            if (strncmp(kRuntimeAlloc, symbol.name, strlen(kRuntimeAlloc)) == 0) {
                                const char* params = symbol.name + strlen(kRuntimeAlloc);
                                RuntimeAllocConstructorPool::Constructor constructor =
                                    gRuntimeAllocConsPool.FindConstructor(symbol.type);
                                if (constructor != 0) {
                                    RuntimeAllocConstructorPool::Destructor destructor =
                                        gRuntimeAllocConsPool.FindDestructor(symbol.type);
                                    int count;
                                    bool isOwned = false;
                                    symbol.data = constructor(params, this, count, isOwned, symbol.name);
                                    if (isOwned && symbol.data != 0) {
                                        RuntimeAllocDestructorEntry* allocation =
                                            new RuntimeAllocDestructorEntry(destructor, symbol.data, count);
                                        allocation->next = RuntimeAllocDestructors;
                                        RuntimeAllocDestructors = allocation;
                                    }
                                    entry->sectionIndex = 1;
                                    entry->address = (char*)symbol.data - sections[entry->sectionIndex].data;
                                    entry->other = OpenObject::kSymbolRuntimeAlloc;
                                    goto again;
                                }
                            }

                            if (!failed) {
                                failed = true;
                                PrintMessage(0, "\n------------------------------------\n");
                                PrintMessage(0, "ERROR: DynamicLoader::Resolve - Failed to resolve the following undefined\nrelocation symbol(s):\n\n");
                            }
                            if (unresolvedCount < kMaxUnresolved) {
                                bool isListed = false;
                                for (int j = 0; j < unresolvedCount; ++j) {
                                    if (object->strings + entry->nameOffset == unresolved[j]) {
                                        isListed = true;
                                        break;
                                    }
                                }
                                if (!isListed) {
                                    unresolved[unresolvedCount++] = object->strings + entry->nameOffset;
                                    PrintMessage(0, "   %s\n", object->strings + entry->nameOffset);
                                }
                            }
                        }
                        value += entry->address;
                        break;
                    }
                    default:
                        PrintMessage(0, "dlopen: Relocation to a symbol type I don't understand! (symbol %s type %d)\n",
                                     object->strings + entry->nameOffset, entry->info & 0xF);
                        break;
                    }

                    unsigned int* target = (unsigned int*)(base + relocation->offset);
                    *target = SwapLong(*target);
                    switch ((unsigned char)relocation->info) {
                    case R_MIPS_NONE:
                    case R_MIPS_16:
                    case R_MIPS_REL32:
                        break;
                    case R_MIPS_32:
                        *target += value;
                        break;
                    case R_MIPS_26:
                        value += (*target & 0x03FFFFFF) << 2;
                        if (((unsigned int)(target + 1) & 0xFC000000) != (value & 0xFC000000))
                            PrintMessage(0, "dlopen: Result of patching jmp instruction is outside of range of possible jump. (%x vs. %x) Aborting.\n",
                                         target + 1, value);
                        *target = (*target & 0xFC000000) | ((value >> 2) & 0x03FFFFFF);
                        break;
                    case R_MIPS_LO16:
                        *(unsigned short*)target += value;
                        break;
                    case R_MIPS_HI16:
                        *(unsigned short*)target += value >> 16;
                        break;
                    case R_MIPS_GPREL16:
                    case R_MIPS_GPREL32:
                        PrintMessage(0, "dlopen: Cannot deal with GP relative relocations. Aborting\n");
                        break;
                    case R_MIPS_LITERAL:
                        PrintMessage(0, "dlopen: Cannot deal with MIPS_LITERAL relocation yet\n");
                        break;
                    case R_MIPS_GOT16:
                        PrintMessage(0, "dlopen: Cannot deal with MIPS_GOT16 relocation yet\n");
                        break;
                    case R_MIPS_PC16:
                    case R_MIPS_CALL16:
                    case R_MIPS_UNUSED1:
                    case R_MIPS_UNUSED2:
                    case R_MIPS_UNUSED3:
                    default:
                        PrintMessage(0, "dlopen: Cannot deal with relocation type %d yet\n", (unsigned char)relocation->info);
                        break;
                    }
                    ++relocation;
                }
            }
        }
        if (failed) {
            PrintMessage(0, "\nPossible causes:\n    - You forgot to add the symbol to the global symbol pool before loading\n      this ELF.\n    - You forgot to provide an address if using an address callback function.\n    - You forgot to load another ELF that contains the symbol before loading\n      this ELF.\n    - If a missing symbol is a rendermethod, you may have forgotten to force\n      linkage.  The code does not explicitly reference rendermethods, so the\n      linker likes to optimize them out.\n    - There is a problem with the ELF file.\n");
            PrintMessage(0, "------------------------------------\n\n");
        }
        RunConstructors();
        mIsResolved = true;
    }
}

 
 
 
 
void DynamicLoader::Initialize(SearchCallback search) {
    int i;
    OpenObject* object = (OpenObject*)EAGLMalloc(sizeof(OpenObject), 0);
    object->header = 0;
    object->loader = this;
    object->next = 0;
    object->strings = 0;
    object->isResolved = false;
    object->symbolCount = 0;
    object->symbols = 0;
    object->sections = 0;
    object->hashLinks = 0;
    object->isDefined = 0;
    object->searchCallback = 0;

    OpenObject::Header* header = (OpenObject::Header*)mpData;
    object->header = header;
    header->type = SwapShort(header->type);
    header->machine = SwapShort(header->machine);
    header->version = SwapLong(header->version);
    header->entry = SwapLong(header->entry);
    header->programHeaderOffset = SwapLong(header->programHeaderOffset);
    header->sectionHeaderOffset = SwapLong(header->sectionHeaderOffset);
    header->flags = SwapLong(header->flags);
    header->headerSize = SwapShort(header->headerSize);
    header->programHeaderSize = SwapShort(header->programHeaderSize);
    header->programHeaderCount = SwapShort(header->programHeaderCount);
    header->sectionHeaderSize = SwapShort(header->sectionHeaderSize);
    header->sectionCount = SwapShort(header->sectionCount);
    header->sectionNamesIndex = SwapShort(header->sectionNamesIndex);

    OpenObject::Section* sections = (OpenObject::Section*)GetData(this, header->sectionHeaderOffset);
    object->symbols = 0;
    object->sections = sections;

    for (i = 0; i < header->sectionCount; ++i) {
        OpenObject::Section& section = sections[i];
        section.nameOffset = SwapLong(section.nameOffset);
        section.type = SwapLong(section.type);
        section.flags = SwapLong(section.flags);
        section.address = SwapLong(section.address);
        section.data = (char*)SwapLong((unsigned int)section.data);
        section.size = SwapLong(section.size);
        section.link = (char*)SwapLong((unsigned int)section.link);
        section.info = (char*)SwapLong((unsigned int)section.info);
        section.alignment = SwapLong(section.alignment);
        section.entrySize = SwapLong(section.entrySize);
        section.data = GetData(this, (unsigned int)section.data);
    }

    const char* sectionNames = sections[header->sectionNamesIndex].data;
    for (i = 0; i < header->sectionCount; ++i) {
        OpenObject::Section& section = sections[i];
        switch (section.type) {
        case SHT_NULL:
        case SHT_PROGBITS:
            break;
        case SHT_SYMTAB:
            section.link = sections[(unsigned int)section.link].data;
            if (strcmp(".symtab", sectionNames + section.nameOffset) == 0) {
                object->symbols = (OpenObject::SymbolEntry*)section.data;
                object->symbolCount = section.size / (int)sizeof(OpenObject::SymbolEntry);
            }
            break;
        case SHT_STRTAB:
            if (strcmp(".strtab", sectionNames + section.nameOffset) == 0) {
                object->strings = section.data;
                char* string = object->strings;
                int remaining = section.size;
                while (remaining > 0) {
                    int length = strlen(string);
                    const char* mark = ":::";
                    if (string[0] == '_' && string[1] == '_') {
                        char* p = string + 2;
                        char* separator = strstr(p, mark);
                        if (separator != 0) {
                            char typeName[128];
                            *separator = 0;
                            strcpy(typeName, p);
                            p = separator + strlen(mark);
                            int nameLength = strlen(p) + 1;
                            memmove(string, p, nameLength);
                            p = string + nameLength;
                            *p = 0x7F;
                            strcpy(p + 1, typeName);
                        }
                    }
                    string += length + 1;
                    remaining -= length + 1;
                }
            }
            break;
        case SHT_RELA:
            if (section.size != 0)
                PrintMessage(0, "dlopen: non empty SHT_RELA section seen. Not supported.\n");
            break;
        case SHT_HASH:
            PrintMessage(0, "dlopen: SHT_HASH section seen. Not supported.\n");
            break;
        case SHT_DYNAMIC:  
            PrintMessage(0, "dlopen: SHT_HASH section seen. Not supported.\n");
            break;
        case SHT_REL:
            section.info = sections[(unsigned int)section.info].data;
            section.link = sections[(unsigned int)section.link].data;
            break;
        case SHT_NOBITS:
            if (section.size != 0)
                PrintMessage(0, "dlopen: SHT_NOBITS section with data seen. Not supported.\n");
            break;
        case SHT_SHLIB:
            PrintMessage(0, "dlopen: SHT_SHLIB section seen. Not supported.\n");
            break;
        case SHT_DYNSYM:
            PrintMessage(0, "dlopen: SHT_DYNSYM section seen. Not supported.\n");
            break;
        case SHT_MIPS_DEBUG:
        case SHT_MIPS_REGINFO:
        case SHT_DVP_OVERLAY_TABLE:
        case SHT_DVP_OVERLAY:
            break;
        default:
            PrintMessage(0, "Unknown section type %d (section %d). Aborting dynamic loading.\n", section.type, i);
            break;
        }
    }

    if (object->symbols == 0)
        PrintMessage(0, "dlopen: Failed to find a symbol table. Aborting\n");

    object->searchCallback = search;
    for (i = 0; i < 256; ++i)
        object->hashBuckets[i] = -1;
    object->hashLinks = (int*)EAGLMalloc(object->symbolCount * sizeof(int), "EAGL::dynamic symbols");
    object->isDefined = (bool*)EAGLMalloc(object->symbolCount * sizeof(bool), "EAGL::dynamic symbols 2");
    for (i = 0; i < object->symbolCount; ++i) {
        OpenObject::SymbolEntry* symbols = object->symbols;
        symbols[i].nameOffset = SwapLong(symbols[i].nameOffset);
        symbols[i].address = SwapLong(symbols[i].address);
        symbols[i].size = SwapLong(symbols[i].size);
        symbols[i].sectionIndex = SwapShort(symbols[i].sectionIndex);

        unsigned int hash = HashName(object->strings + symbols[i].nameOffset);
        object->hashLinks[i] = object->hashBuckets[(unsigned char)hash];
        object->hashBuckets[(unsigned char)hash] = i;

        unsigned int section = symbols[i].sectionIndex;
        if (section != 0 && section < header->sectionCount)
            object->isDefined[i] = true;
        else
            object->isDefined[i] = false;
    }

    object->next = gOpenObjects;
    if (object->next != 0)
        object->next->previous = object;
    object->previous = 0;
    gOpenObjects = object;
    handle = object;
}

 
bool DynamicLoader::DoVersionCheck() {
    return true;
}

 
DynamicLoader::~DynamicLoader() {
    Release();
    RunDestructors();
    if (mpPatchAddresses32 != 0)
        EAGLFree(mpPatchAddresses32, mMaxPatchAddresses);
    mpPatchAddresses32 = 0;
}

 
 
int dlclose(void* handle) {
    OpenObject* object = (OpenObject*)handle;
    int result = 1;
    if (object != 0) {
        if (object->previous != 0)
            object->previous->next = object->next;
        else
            gOpenObjects = object->next;
        if (object->next != 0)
            object->next->previous = object->previous;
        if (object->hashLinks != 0)
            EAGLFree(object->hashLinks, object->symbolCount * sizeof(*object->hashLinks));
        if (object->isDefined != 0)
            EAGLFree(object->isDefined, object->symbolCount * sizeof(*object->isDefined));
        result = 0;
        EAGLFree(object, sizeof(*object));
    }
    return result;
}

 
void DynamicLoader::Release() {
    if (handle != 0) {
        dlclose(handle);
        handle = 0;
    }
    mIsResolved = false;
}

 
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

 
int DynamicLoader::GetSymbolCount() const {
    const OpenObject* object = (const OpenObject*)handle;
    if (object == 0)
        return 0;
    return object->symbolCount;
}

 
 
static inline const char* FindType(const char* end) {
    if (end[1] != 0x7F)
        return end;
    return end + 2;
}

 
bool DynamicLoader::GetAddr(const char* type, const char* name, void*& result) const {
    result = 0;
    const OpenObject* object = (const OpenObject*)handle;
    if (object == 0)
        return false;

    const OpenObject::SymbolEntry* symbols = object->symbols;
    int i = object->hashBuckets[HashName(name) & 0xFF];
    while (i != -1) {
        if ((unsigned int)i > (unsigned int)object->symbolCount) {
            PrintMessage(0,
                         "DynamicLoader::GetAddr() -- INTERNAL ERROR: Bad i value %d (chain size %d)!\n",
                         i, object->symbolCount);
        } else {
            const char* entryName = object->strings + symbols[i].nameOffset;
            const char* entryType = FindType(entryName + strlen(name));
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

    symbol.isInternalRef = symbols[index].other < OpenObject::kSymbolFromObject ||
                           symbols[index].other > OpenObject::kSymbolRuntimeAlloc;

    int section = symbols[index].sectionIndex;
    if (symbols[index].other == OpenObject::kSymbolAbsolute)
        symbol.data = (void*)symbols[index].address;
    else if (section > 0 && section < object->header->sectionCount)
        symbol.data = object->sections[section].data + symbols[index].address;
    return symbol;
}

 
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

 
bool DynamicLoader::GetNextAddr(const char* type, int& index, void*& result) const {
    Symbol found;
    if (GetNextSymbol(type, index, found)) {
        result = found.data;
        return true;
    }
    return false;
}

 
char* DynamicLoader::AddSymbol(const char* name, void* address) {
    return gSymbolPool.AddSymbol(name, address);
}

 
void DynamicLoader::RemoveSymbol(const char* name) {
    gSymbolPool.RemoveSymbol(name);
}

 
void* DynamicLoader::SearchSymbol(const char* name, bool& found) {
    return gSymbolPool.Search(name, found);
}

 
void* dlsym(void* handle, const char* name) {
    const OpenObject* object = (const OpenObject*)handle;
    const OpenObject::SymbolEntry* symbols = object->symbols;
    int index = object->hashBuckets[HashName(name) & 0xFF];
    while (index != -1) {
        if ((unsigned int)index > (unsigned int)object->symbolCount) {
            EAGL::PrintMessage(0, "dlsym: Internal error. Bad j value %d (chain size %d)!\n",
                               index, object->symbolCount);
        }
        if (object->isDefined[index]) {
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
