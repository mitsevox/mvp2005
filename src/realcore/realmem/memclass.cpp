#include "memalloc.h"
#include "realcore/realmem.h"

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
