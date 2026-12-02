#ifndef REALCORE_REALMEM_MEMALLOC_H
#define REALCORE_REALMEM_MEMALLOC_H

#include "realcore/realsystem/realsystem.h"

// Allocator block header. No complete layout is present in the retail libmatd.a DWARF.
struct MEMBLOCK {
    unsigned short tag;
    unsigned short classFlags;
    int size;
    MEMBLOCK* next;
    MEMBLOCK* previous;
};

// A free block uses the first two words after its header for the free list.
struct MEMFREE : MEMBLOCK {
    MEMFREE* nextFree;
    MEMFREE* previousFree;
};

// In progress. MEMCLASS_create establishes the boundary links, free list and mutex.
struct MEMCLASS {
    // +0x00..+0x07 before first. The heap name starts here. Its declared capacity is unknown.
    unsigned char mPad00[8];
    MEMBLOCK* first;
    MEMBLOCK* last;
    MEMFREE freeList;
    // +0x28..+0x2F between freeList and blockOverhead. The two alignment words have unknown declarations.
    unsigned char mPad28[8];
    int blockOverhead;
    // +0x34..+0x37 between blockOverhead and useMutex. The class selector and flags are stored here.
    // The original member declaration is unknown.
    unsigned char mPad34[4];
    int useMutex;
    MUTEX mutex;
    void* arena;
};

extern MEMCLASS* memclass[64];
extern int mb_default;

extern "C" int MEMCLASS_create(int, const char*, void*, int, int, int, int, int, int, int);
extern "C" int MEM_free(void* pointer);

void* MEM_allocaligna(const char* name, int size, int alignment, int offset, int memoryClass,
                     bool mode);
MEMBLOCK* FREE_findlargest(MEMCLASS* heap, int, int);
int FREE_gettotalfree(MEMCLASS* heap, int);
int checksentinel(MEMBLOCK* block);

#endif
