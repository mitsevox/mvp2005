// sympool.h: EAGL's symbol pool, the table of named addresses its dynamic loader resolves loaded
// data against (libeaglSNz.a(sympool.o) in the FIFA 2005 and UEFA CL 04-05 maps). The file name is
// ours. Layouts are EA's, from the DWARF in the disc's libmatd.a (InstanceCrowd.o .debug offsets;
// all 25 objects agree). Left out: the inline members whose bodies it does not record
// (SymbolPool's GetSize, and the operator new and delete overloads other than the one used here).
#ifndef EAGL_SYMPOOL_H
#define EAGL_SYMPOOL_H

#include "eagl/base.h"

namespace EAGL {

// One named address (0x12FD5). The name's characters follow the entry in the same allocation.
struct SymbolEntry {
    void* Address; // 0x0
};

// A function in the pool's list (0x13612).
struct FunctionEntry {
    void (*Address)(); // 0x0; the DWARF records a pointer to a function type (0x139A3)
    FunctionEntry* Prev; // 0x4
    FunctionEntry* Next; // 0x8

    // EAGL's allocator macro; the DWARF's __dl(ptr, size).
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
};

// A hash table of symbols by name, with open addressing; it doubles when it fills (0x13CE9).
class SymbolPool {
public:
    typedef unsigned int Position; // 0x13E01

    unsigned int mTableSize;        // 0x00, the number of symbols in the table
    unsigned int mTableLength;      // 0x04, the number of slots
    SymbolEntry** mpSymbolTable;    // 0x08
    unsigned int mSymbolTableCRC32; // 0x0C
    FunctionEntry* mpFunctions;     // 0x10

    // EAGL's allocator macro; the DWARF's __dl(ptr, size).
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

// The number of slots a new table starts with (256); its name is a guess.
extern unsigned int gSymbolPoolInitialLength;

} // namespace EAGL

#endif
