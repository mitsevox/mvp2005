// FIFA 2005 places both unused-space queries in memunused.cpp. The preceding boundary remains provisional.
#include "memalloc.h"

// Returns the largest free block size, or zero when the selected heap has none.
extern "C" int MEM_largestunused(int memoryClass) {
    if (!memoryClass) {
        memoryClass = mb_default;
    }
    MEMCLASS* heap = memclass[memoryClass & 63];
    if (heap->useMutex) {
        MUTEX_lock(&heap->mutex);
    }
    MEMBLOCK* block = FREE_findlargest(heap, 0, 0);
    if (heap->useMutex) {
        MUTEX_unlock(&heap->mutex);
    }
    return block ? block->size : 0;
}

// Gives the selected heap's available bytes after accounting for block headers.
extern "C" int MEM_totalunused(int memoryClass) {
    if (!memoryClass) {
        memoryClass = mb_default;
    }
    MEMCLASS* heap = memclass[memoryClass & 63];
    if (heap->useMutex) {
        MUTEX_lock(&heap->mutex);
    }
    int size = FREE_gettotalfree(heap, 0);
    if (heap->useMutex) {
        MUTEX_unlock(&heap->mutex);
    }
    return size;
}
