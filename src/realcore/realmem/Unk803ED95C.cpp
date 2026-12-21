#include "memalloc.h"

#include <dolphin/os/OSAlloc.h>

extern "C" int MEM_initadr(void* address, int size);
void MEM_exit();
int MEM_getarenasize();
void MEM_initosheap();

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
        if (gMemHooks.beforeFree) {
            int usedSize = (char*)block->next - (char*)block;
            SetHookInfo(&info, MEM_getblockname(pointer), block, usedSize, 0, 0, block->classFlags,
                        pointer, block->size);
            event = &info;
            gMemHooks.beforeFree(event);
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

        if (gMemHooks.afterFree) {
            if (!event) {
                SetHookInfo(&info, 0, 0, 0, 0, 0, 0, pointer, 0);
                event = &info;
            }
            gMemHooks.afterFree(event);
        }
        if (heap->useMutex) {
            MUTEX_unlock(&heap->mutex);
        }
    }
    return 1;
}

// Builds the default memory class over an OS heap allocation.
int MEM_initheap(int size) {
    int result = 0;
    REAL_addexit(MEM_exit);
    MEM_initosheap();
    void* memory = OSAlloc(size);
    if (memory) {
        result = MEM_initadr(memory, size);
        memclass[0]->arena = memory;
    }
    return result;
}

// Gives the default memory class the remaining arena capacity.
int MEM_initarena() {
    return MEM_initheap(MEM_getarenasize());
}
