// sympool.cpp: libeaglSNz.a(sympool.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name is
// theirs. The symbol pool: a hash table that maps names to addresses, which the dynamic loader
// fills with the game's and EAGL's exported variables and reads when it fixes up loaded data.
#include "eagl/sympool.h"
#include <string.h>

using namespace EAGL;
using namespace EAGLInternal;

// A new table has 256 slots.
unsigned int EAGL::gSymbolPoolInitialLength = 256;

// The name's hash: each character folded in with the hash shifted left by five.
static inline unsigned int Hash(const char* name) {
    unsigned int hash = 0;
    for (int i = 0; name[i] != 0; i++)
        hash ^= (hash << 5) ^ name[i];
    return hash;
}

// Puts an entry in the first free slot from the name's hash. The table is made on first use, and
// when it fills, it doubles and every entry is put in again.
void SymbolPool::Insert(const char* name, void* entry) {
    if (mpSymbolTable == 0) {
        mTableLength = gSymbolPoolInitialLength;
        mpSymbolTable = (SymbolEntry**)EAGLMalloc(mTableLength * sizeof(SymbolEntry*),
                                                  "EAGL::SymbolPool::mpSymbolTable");
        for (unsigned int i = 0; i < mTableLength; i++)
            mpSymbolTable[i] = 0;
    }

    Position position = Hash(name) % mTableLength;
    while (mpSymbolTable[position] != 0)
        if (++position >= mTableLength)
            position = 0;
    mpSymbolTable[position] = (SymbolEntry*)entry;

    if (++mTableSize >= mTableLength) {
        int oldLength = mTableLength;
        mTableLength = oldLength * 2;
        SymbolEntry** oldTable = mpSymbolTable;
        mpSymbolTable = (SymbolEntry**)EAGLMalloc(mTableLength * sizeof(SymbolEntry*),
                                                  "EAGL::SymbolPool::mpSymbolTable");
        for (unsigned int i = 0; i < mTableLength; i++)
            mpSymbolTable[i] = 0;
        mTableSize = 0;
        for (int i = 0; i < oldLength; i++)
            Insert((char*)(oldTable[i] + 1), oldTable[i]);
        if (oldTable != 0)
            EAGLFree(oldTable, oldLength * sizeof(SymbolEntry*));
    }
}

// Takes the named symbol out of the table and frees it.
void SymbolPool::RemoveSymbol(const char* name) {
    if (mpSymbolTable == 0)
        return;

    Position position = Hash(name) % mTableLength;
    unsigned int tries = 0;
    while (mpSymbolTable[position] == 0 || strcmp(name, (char*)(mpSymbolTable[position] + 1)) != 0) {
        if (tries > mTableLength)
            return;
        if (++position >= mTableLength)
            position = 0;
        tries++;
    }

    SymbolEntry* entry = mpSymbolTable[position];
    if (entry != 0) {
        EAGLFree(entry, strlen((char*)(entry + 1)) + 1 + sizeof(SymbolEntry));
        mpSymbolTable[position] = 0;
        mTableSize--;
    }
}

// The address of a name, and whether the pool has it. An empty slot doesn't end the search, because
// RemoveSymbol leaves holes. The loop tests the slot for null a second time after the names compare
// equal, which can never be true there.
void* SymbolPool::Search(const char* name, bool& found) {
    if (mpSymbolTable == 0) {
        found = false;
        return 0;
    }

    Position position = Hash(name) % mTableLength;
    unsigned int tries = 0;
    SymbolEntry* entry;
    while (mpSymbolTable[position] == 0 ||
           strcmp(name, (char*)(mpSymbolTable[position] + 1)) != 0 ||
           mpSymbolTable[position] == 0) {
        if (tries > mTableLength)
            goto notFound;
        if (++position >= mTableLength)
            position = 0;
        tries++;
    }
    entry = mpSymbolTable[position];
    found = true;
    return entry->Address;

notFound:
    found = false;
    return 0;
}

// An empty pool; its table is made on the first insert.
SymbolPool::SymbolPool() {
    mTableSize = 0;
    mTableLength = gSymbolPoolInitialLength;
    mpSymbolTable = 0;
    mpFunctions = 0;
}

// Frees every symbol and the table itself.
void SymbolPool::FreeMemory() {
    Empty();
    if (mpSymbolTable != 0) {
        EAGLFree(mpSymbolTable, mTableLength * sizeof(SymbolEntry*));
        mpSymbolTable = 0;
    }
}

// Frees every symbol and the table.
SymbolPool::~SymbolPool() {
    Empty();
    if (mpSymbolTable != 0) {
        EAGLFree(mpSymbolTable, mTableLength * sizeof(SymbolEntry*));
        mpSymbolTable = 0;
    }
}

// Adds a name for an address. The pool keeps its own copy of the name and returns it.
char* SymbolPool::AddSymbol(const char* name, void* address) {
    SymbolEntry* entry =
        (SymbolEntry*)EAGLMalloc(strlen(name) + 1 + sizeof(SymbolEntry), "EAGL::SymbolEntry");
    char* copy = (char*)(entry + 1);
    entry->Address = address;
    strcpy(copy, name);
    Insert(name, entry);
    return copy;
}

// Frees every symbol and function entry, keeping the table.
void SymbolPool::Empty() {
    if (mpSymbolTable != 0) {
        for (unsigned int i = 0; i < mTableLength; i++) {
            SymbolEntry* entry = mpSymbolTable[i];
            if (entry != 0)
                EAGLFree(entry, strlen((char*)(entry + 1)) + 1 + sizeof(SymbolEntry));
            mpSymbolTable[i] = 0;
        }
    }
    mTableSize = 0;
    while (mpFunctions != 0) {
        FunctionEntry* function = mpFunctions;
        mpFunctions = function->Next;
        EAGLFree(function, sizeof(FunctionEntry));
    }
    mpFunctions = 0;
}
