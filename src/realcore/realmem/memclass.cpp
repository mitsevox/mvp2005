// The memory classes: heaps that the game makes and names.
#include "memalloc.h"
#include "realcore/realmem.h"
#include "libc/stdio.h"
#include "libc/string.h"

#include <dolphin/os/OSAlloc.h>

// Installs a heap with boundary headers and one initial free block.
extern "C" int MEMCLASS_create(int memoryClass, const char* name, void* address, int size,
                               int alignment, int specialAlignment, int blockOverhead,
                               int useEndMarker, int classFlag1000, int useMutex) {
    char label[256];
    int classFlags = memoryClass;
    if (useEndMarker) {
        classFlags |= 0x2000;
    }
    if (classFlag1000) {
        classFlags |= 0x1000;
    }

    MEMBLOCK* first = (MEMBLOCK*)address;
    unsigned int firstFreeAddress = (unsigned int)(first + 1) + sizeof(MEMCLASS) + blockOverhead;
    unsigned int alignmentPadding = specialAlignment - 1 + 3 * sizeof(MEMBLOCK);
    MEMBLOCK* freeBlock = (MEMBLOCK*)(((firstFreeAddress + alignmentPadding) &
                                       -specialAlignment) - sizeof(MEMBLOCK));
    MEMBLOCK* last = (MEMBLOCK*)((char*)address + size - (blockOverhead + 3 * sizeof(MEMBLOCK)));

    sprintf(label, "%s LOW", name);
    MEMCLASS* heap = (MEMCLASS*)(first + 1);
    MEM_initblock(first, label, sizeof(MEMCLASS), blockOverhead, 0x4253, classFlags | 0x8000,
                  0, freeBlock);
    MEM_initblock(freeBlock, 0, (char*)last - (char*)freeBlock - sizeof(MEMBLOCK), blockOverhead,
                  0x4246, classFlags, first, last);
    sprintf(label, "%s HIGH", name);
    MEM_initblock(last, label, 0, blockOverhead, 0x4253, classFlags | 0x8100, freeBlock, 0);

    memclass[memoryClass & 63] = heap;
    MEM_fill(heap, 0, sizeof(MEMCLASS));
    // The name copy precedes the stores to the boundary links in the heap prefix.
    strcpy((char*)heap, name);
    heap->last = last;
    heap->first = first;
    first->tag = 0x4253;
    heap->last->tag = 0x4253;
    heap->alignment = alignment;
    heap->specialAlignment = specialAlignment;
    heap->blockOverhead = blockOverhead;
    heap->classFlags = classFlags;
    heap->freeList.tag = 0x4253;
    heap->freeList.nextFree = &heap->freeList;
    heap->freeList.previousFree = &heap->freeList;
    heap->freeList.size = 0x7fffffff;
    heap->useMutex = 0;
    FREE_add(heap, freeBlock);

    if (useMutex) {
        MUTEX_create(&heap->mutex);
        heap->useMutex = 1;
    }
    return freeBlock->size;
}

// Clears a registered memory class and releases its optional mutex.
extern "C" int MEMCLASS_remove(int memoryClass) {
    int index = memoryClass & 63;
    int removed = 0;
    MEMCLASS* heap = memclass[index];
    if (heap) {
        if (heap->useMutex) {
            MUTEX_destroy(&heap->mutex);
        }
        MEM_fill(heap, 0, sizeof(MEMCLASS));
        memclass[index] = 0;
        removed = 1;
    }
    return removed;
}

// Releases allocated blocks in a class until it reaches the end or a release fails.
extern "C" int MEMCLASS_purge(int memoryClass) {
    int result = 1;
    MEMBLOCK* block = memclass[memoryClass & 63]->first;
    while (block && result) {
        if (!(block->classFlags & 0xC000)) {
            result = MEM_free(block + 1);
        }
        block = block->next;
    }
    return result;
}

// Finds the lowest unused registry slot above the two reserved slots.
int MEMCLASS_findunused() {
    int index = 2;
    if (memclass[index]) {
        MEMCLASS** slot = &memclass[index];
        do {
            if (++index >= 64) {
                return index;
            }
        } while (*++slot);
    }
    return index;
}
