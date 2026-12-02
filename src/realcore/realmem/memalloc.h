#ifndef REALCORE_REALMEM_MEMALLOC_H
#define REALCORE_REALMEM_MEMALLOC_H

#include "realcore/realsystem/realsystem.h"

// Allocator block header. No complete layout is present in the retail libmatd.a DWARF.
struct MEMBLOCK {
    unsigned short tag;
    unsigned short classFlags;
    int size;
    MEMBLOCK* previous;
    MEMBLOCK* next;
};

// In progress. Unused-space queries only need the heap's optional mutex.
struct MEMCLASS {
    unsigned char mPad00[0x38]; // Earlier heap-class fields are unresolved.
    int useMutex;
    MUTEX mutex;
};

extern MEMCLASS* memclass[64];
extern int mb_default;

extern "C" int MEMCLASS_create(int, const char*, void*, int, int, int, int, int, int, int);

MEMBLOCK* FREE_findlargest(MEMCLASS* heap, int, int);
int FREE_gettotalfree(MEMCLASS* heap, int);

#endif
