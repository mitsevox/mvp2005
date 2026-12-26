// Releases memory.
#include "memalloc.h"

// Releases an allocation. The block joins any free neighbour, and if the allocated block before it
// has unused room at its end, that room is joined in too. Releasing null succeeds.
extern "C" int MEM_free(void* pointer) {
    if (pointer) {
        MEMBLOCK* block = (MEMBLOCK*)pointer - 1;
        MEMCLASS* heap = memclass[block->classFlags & 63];
        if (!heap) {
            return 0;
        }
        if (heap->useMutex) {
            MUTEX_lock(&heap->mutex);
        }

        MEMHOOKINFO info;
        MEMHOOKINFO* event = 0;
        if (Realmem::gAllocFreeCallbacks.beforeFree) {
            int usedSize = (char*)block->next - (char*)block;
            SetHookInfo(&info, MEM_getblockname(pointer), block, usedSize, 0, 0, block->classFlags,
                        pointer, block->size);
            event = &info;
            Realmem::gAllocFreeCallbacks.beforeFree(event);
        }

        MEMBLOCK* before = block->previous;
        MEMBLOCK* after = block->next;
        if (before->classFlags & 0x4000) {
            FREE_remove(before);
            block = before;
            before = block->previous;
            block->next = after;
            before->next = block;
            after->previous = block;
        }
        if (after->classFlags & 0x4000) {
            FREE_remove(after);
            after = after->next;
            block->previous = before;
            block->next = after;
            after->previous = block;
        }
        if (!(before->classFlags & 0xC000)) {
            int size = Max(before->size + MEM_getblockoverhead(0, before->classFlags), 8);
            MEMBLOCK* end = (MEMBLOCK*)((char*)before + ((size + sizeof(MEMBLOCK) + 3) & ~3));
            if (block != end) {
                end->classFlags = block->classFlags;
                block = end;
                block->next = after;
                block->previous = before;
                before->next = block;
                after->previous = block;
            }
        }
        FREE_add(heap, block);

        if (Realmem::gAllocFreeCallbacks.afterFree) {
            if (!event) {
                SetHookInfo(&info, 0, 0, 0, 0, 0, 0, pointer, 0);
                event = &info;
            }
            Realmem::gAllocFreeCallbacks.afterFree(event);
        }
        if (heap->useMutex) {
            MUTEX_unlock(&heap->mutex);
        }
    }
    return 1;
}
