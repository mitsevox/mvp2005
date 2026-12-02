#include "memalloc.h"

#include <dolphin/os.h>
#include <dolphin/os/OSAlloc.h>

extern int lbl_806EEA00;
extern int lbl_806EEA08;
extern int lbl_806EEA0C;

// Checks that a block's immediate neighbors link back to it.
int checkblocklinks(MEMBLOCK* block) {
    int valid = 0;
    if (block) {
        if (block->tag == 0x4253) {
            if (block->classFlags & 0x8000) {
                valid = 1;
            } else {
                lbl_806EEA00 = 2;
            }
        } else if (block->tag == 0x4246) {
            if (block->classFlags & 0x4000) {
                MEMFREE* freeBlock = (MEMFREE*)block;
                valid = freeBlock->nextFree && freeBlock->nextFree->previousFree == freeBlock &&
                        freeBlock->previousFree && freeBlock->previousFree->nextFree == freeBlock;
                if (!valid) {
                    lbl_806EEA00 = 5;
                }
            }
        } else if (block->tag == 0x424D) {
            valid = block->next && block->next->previous == block &&
                    block->previous && block->previous->next == block;
            if (!valid) {
                lbl_806EEA00 = 5;
            }
        } else {
            lbl_806EEA00 = 4;
        }
    }
    return valid;
}

// Confirms the free list joins its sentinel in both directions.
int checkfreelist(MEMFREE* block) {
    MEMFREE* start = block;
    int valid = 0;
    do {
        block = block->nextFree;
    } while (block->tag == 0x4246 && (block->classFlags & 0x4000));
    if (block->tag == 0x4253) {
        do {
            block = block->previousFree;
        } while (block->tag == 0x4246 && (block->classFlags & 0x4000));
        if (block == start) {
            valid = 1;
        }
    }
    if (!valid) {
        lbl_806EEA00 = 6;
    }
    return valid;
}

// Verifies the block chain and free list under the heap's optional lock.
int MEMCLASS_validate(int memoryClass) {
    MEMCLASS* heap = memclass[memoryClass & 63];
    if (heap->useMutex) {
        MUTEX_lock(&heap->mutex);
    }
    MEMBLOCK* block = heap->first;
    int valid;
    do {
        valid = checksentinel(block) && checkblocklinks(block);
        if (valid) {
            block = block->next;
        }
    } while (block && valid);
    if (valid) {
        valid = checkfreelist(&heap->freeList);
    }
    if (heap->useMutex) {
        MUTEX_unlock(&heap->mutex);
    }
    return valid;
}

// Checks every installed memory class until one fails validation.
int MEM_validateclasses() {
    int valid = 1;
    int memoryClass = 0;
    MEMCLASS** slot = memclass;
    do {
        if (*slot++) {
            valid = MEMCLASS_validate(memoryClass);
        }
    } while (++memoryClass < 64 && valid);
    return valid;
}

// Reports the arena space left after alignment and the arena reserve.
int MEM_getarenasize() {
    int size;
    if (lbl_806EEA0C) {
        size = 0;
    } else {
        char* low = (char*)OSGetArenaLo();
        char* high = (char*)OSGetArenaHi();
        low = (char*)OSRoundUp32B(low);
        high = (char*)OSRoundDown32B(high);
        size = high - low - lbl_806EEA08;
    }
    return size;
}

// Installs the OS allocation heap over the remaining arena the first time it is used.
void MEM_initosheap() {
    if (!lbl_806EEA0C) {
        lbl_806EEA0C = 1;
        void* low = OSGetArenaLo();
        void* high = OSGetArenaHi();
        low = OSInitAlloc(low, high, 1);
        high = (void*)OSRoundDown32B(high);
        OSSetArenaLo(low);
        OSSetCurrentHeap(OSCreateHeap((void*)OSRoundUp32B(low), high));
        OSSetArenaLo(high);
    }
}
