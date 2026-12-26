// Allocates memory.
#include "memalloc.h"

MEMHOOKS Realmem::gAllocFreeCallbacks;

// Called when an allocation fails. Returning 1 asks for another try.
int (*MEM_allocfailcallback)(int, int size, int memoryClass) = 0;

// Returns the extra bytes included in a block request for the selected heap.
int MEM_getblockoverhead(const void*, int memoryClass) {
    return memclass[memoryClass & 63]->blockOverhead;
}

// Takes a named block from the selected heap. The offset names the byte of the payload that must
// meet the alignment. Class flag 0x100 places the block at the top of the free space instead of the
// bottom, 0x200 uses the largest free block and 0x400 uses the heap's special alignment.
void* MEM_allocaligna(const char* name, int size, int alignment, int offset, int memoryClass,
                      bool) {
    MEMHOOKINFO info;
    char* payload = 0;
    MEMHOOKINFO* event = 0;
    if (size < 0 || (alignment & (alignment - 1)) || offset < 0 || offset > size) {
        return 0;
    }
    if (memoryClass == 0) {
        memoryClass = mb_default;
    }
    MEMCLASS* heap = memclass[memoryClass & 63];
    if (!heap) {
        return 0;
    }
    if (Realmem::gAllocFreeCallbacks.beforeAlloc) {
        SetHookInfo(&info, name, 0, 0, alignment, offset, memoryClass, 0, size);
        event = &info;
        Realmem::gAllocFreeCallbacks.beforeAlloc(event);
    }

    MEMBLOCK* block;
    int retry;
    do {
        retry = 0;
        if (heap->useMutex) {
            MUTEX_lock(&heap->mutex);
        }

        int heapMask = heap->alignment - 1;
        int mask;
        if (alignment == 0) {
            if (memoryClass & 0x400) {
                mask = heap->specialAlignment - 1;
            } else {
                mask = heapMask;
            }
        } else {
            mask = alignment - 1;
        }
        int used = Max(size + MEM_getblockoverhead(0, memoryClass), 8);
        if (mask < 3) {
            mask = 3;
        }
        if (memoryClass & 0x100) {
            mask = Max(heapMask, mask);
        }

        int total = used + sizeof(MEMBLOCK);
        int padding = mask;
        if (memoryClass & 0x200) {
            block = FREE_findlargest(heap, total, memoryClass & 0x100);
        } else if (memoryClass & 0x100) {
            block = FREE_find(heap, total, memoryClass & 0x100, offset - used, mask, padding);
        } else {
            block = FREE_find(heap, total, 0, offset + sizeof(MEMBLOCK), mask, padding);
        }
        total += padding;

        if (block) {
            // The new header can land on the free block's links, so they are kept first.
            MEMBLOCK links;
            int blockSize = block->size;
            FREE_remove(block);
            links.next = block->next;
            links.previous = block->previous;

            MEMBLOCK* rest;
            if (memoryClass & 0x100) {
                char* start = (char*)block + blockSize - used;
                rest = (MEMBLOCK*)(((int)block + 3) & ~3);
                payload = (char*)(((int)start + offset) & ~mask) - offset;
            } else {
                char* start = (char*)block + (mask + sizeof(MEMBLOCK));
                rest = (MEMBLOCK*)(((int)block + total + 3) & ~3);
                payload = (char*)(((int)start + offset) & ~mask) - offset;
            }
            block = (MEMBLOCK*)payload - 1;
            block->next = links.next;
            block->previous = links.previous;

            int remaining;
            if (memoryClass & 0x100) {
                remaining = (((int)block + blockSize - total) & ~heapMask) -
                            (((int)block + heapMask) & ~heapMask);
            } else {
                remaining = (((int)block + blockSize) & ~heapMask) -
                            (((int)block + total + heapMask) & ~heapMask);
            }
            if (remaining >= 0x30) {
                if (memoryClass & 0x100) {
                    rest->next->previous = block;
                    block->next = rest->next;
                    block->previous = rest;
                    MEM_initblock(rest, 0, 0, 0, 0x4246, 0, rest->previous, block);
                    FREE_add(heap, rest);
                } else {
                    block->next->previous = rest;
                    block->previous->next = block;
                    MEM_initblock(rest, 0, 0, 0, 0x4246, 0, block, block->next);
                    FREE_add(heap, rest);
                    block->next = rest;
                }
            } else {
                block->next->previous = block;
                block->previous->next = block;
            }
            MEM_initblock((MEMBLOCK*)payload - 1, 0, size, heap->blockOverhead, 0x424D, memoryClass,
                          block->previous, block->next);
        } else if (MEM_allocfailcallback) {
            retry = MEM_allocfailcallback(0, size, memoryClass);
        }
        if (heap->useMutex) {
            MUTEX_unlock(&heap->mutex);
        }
    } while (retry == 1);

    if (Realmem::gAllocFreeCallbacks.afterAlloc) {
        if (block) {
            int usedSize = (char*)block->next - (char*)block;
            if (!event) {
                SetHookInfo(&info, name, block, usedSize, alignment, offset, memoryClass, payload,
                            size);
                event = &info;
            }
            event->block = block;
            event->usedSize = usedSize;
            event->size = size;
            event->pointer = payload;
        } else if (!event) {
            SetHookInfo(&info, name, 0, 0, alignment, offset, memoryClass, 0, size);
            event = &info;
        }
        Realmem::gAllocFreeCallbacks.afterAlloc(event);
    }
    return payload;
}

// Forwards an allocation with caller-specified alignment and offset.
extern "C" void* MEM_allocalign(const char* name, int size, int alignment, int offset,
                                int memoryClass) {
    return MEM_allocaligna(name, size, alignment, offset, memoryClass, true);
}

// Requests a named allocation using the selected heap's alignment.
extern "C" void* MEM_alloc(const char* name, int size, int memoryClass) {
    return MEM_allocaligna(name, size, 0, 0, memoryClass, true);
}

// Issues a named request with the alternate mode argument.
extern "C" void* MEM_allocz(const char* name, int size, int memoryClass) {
    return MEM_allocaligna(name, size, 0, 0, memoryClass, false);
}

// Issues an unnamed size request on the default heap.
extern "C" void* MEM_allocsize(int size) {
    return MEM_allocaligna(0, size, 0, 0, 0, true);
}
