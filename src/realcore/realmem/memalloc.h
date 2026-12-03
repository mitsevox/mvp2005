#ifndef REALCORE_REALMEM_MEMALLOC_H
#define REALCORE_REALMEM_MEMALLOC_H

#include "realcore/realmem.h"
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
    int alignment;
    int specialAlignment;
    int blockOverhead;
    int classFlags;
    int useMutex;
    MUTEX mutex;
    void* arena;
};

extern MEMCLASS* memclass[64];
extern int mb_default;

extern "C" int MEM_free(void* pointer);

void* MEM_allocaligna(const char* name, int size, int alignment, int offset, int memoryClass,
                     bool mode);
int MEM_initblock(MEMBLOCK* block, const char* name, int size, int blockOverhead,
                  unsigned short tag, int classFlags, MEMBLOCK* previous, MEMBLOCK* next);
void FREE_add(MEMCLASS* heap, MEMBLOCK* block);
MEMBLOCK* FREE_findlargest(MEMCLASS* heap, int, int);
int FREE_gettotalfree(MEMCLASS* heap, int);
int checksentinel(MEMBLOCK* block);

#endif
