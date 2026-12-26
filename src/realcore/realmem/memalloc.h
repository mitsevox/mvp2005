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

// What a memory hook is told about one allocation or release.
struct MEMHOOKINFO {
    const char* name;
    MEMBLOCK* block;
    int usedSize;
    int alignment;
    int offset;
    int classFlags;
    void* pointer;
    int size;
};

typedef void (*MEMHOOK)(MEMHOOKINFO* info);

// Callbacks called before and after each allocation and release, when set. None are set at startup.
struct MEMHOOKS {
    MEMHOOK beforeAlloc;
    MEMHOOK afterAlloc;
    MEMHOOK beforeFree;
    MEMHOOK afterFree;

    MEMHOOKS() {
        beforeAlloc = 0;
        afterAlloc = 0;
        beforeFree = 0;
        afterFree = 0;
    }
};

namespace Realmem {
extern MEMHOOKS gAllocFreeCallbacks;
}
extern MEMCLASS* memclass[64];
extern int mb_default;

void* MEM_allocaligna(const char* name, int size, int alignment, int offset, int memoryClass,
                     bool mode);
int MEM_initblock(MEMBLOCK* block, const char* name, int size, int blockOverhead,
                  unsigned short tag, int classFlags, MEMBLOCK* previous, MEMBLOCK* next);
const char* MEM_getblockname(const void* pointer);
int MEM_getblockoverhead(const void* pointer, int memoryClass);
void FREE_add(MEMCLASS* heap, MEMBLOCK* block);
void FREE_remove(MEMBLOCK* block);
MEMBLOCK* FREE_find(MEMCLASS* heap, int size, int backwards, int offset, unsigned int mask,
                    int& padding);
MEMBLOCK* FREE_findlargest(MEMCLASS* heap, int minimum, int backwards);
int FREE_gettotalfree(MEMCLASS* heap, int);
int checksentinel(MEMBLOCK* block);

inline int Max(int a, int b) {
    return a < b ? b : a;
}

// Fills in what a hook is told.
inline void SetHookInfo(MEMHOOKINFO* info, const char* name, MEMBLOCK* block, int usedSize,
                        int alignment, int offset, int classFlags, void* pointer, int size) {
    info->name = name;
    info->block = block;
    info->usedSize = usedSize;
    info->alignment = alignment;
    info->offset = offset;
    info->classFlags = classFlags;
    info->pointer = pointer;
    info->size = size;
}

#endif
