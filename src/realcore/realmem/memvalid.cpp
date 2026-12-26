// Checks a heap for damage.
#include "memalloc.h"

// Reads a big-endian word from any address.
inline unsigned int GetBigEndian32(const unsigned char* data) {
    return (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
}

// What a check of a heap can find wrong.
enum {
    kHeapErrorBadFreeLink = 1,  // A link of the free list does not lead to a free block or the sentinel.
    kHeapErrorBadSentinel = 2,  // The sentinel is not marked as one.
    kHeapErrorOverrun = 3,      // The word behind a block in use was written over.
    kHeapErrorUnknownTag = 4,   // A block is neither in use, free nor the sentinel.
    kHeapErrorBrokenLinks = 5,  // A block's neighbors do not link back to it.
    kHeapErrorBadFreeList = 6   // The free list does not lead back to the sentinel both ways.
};

static int sHeapError = 0; // What the last failed check found wrong. Nothing reads it.

// Checks that a free-list link points to a block or sentinel in memory.
int checkfreeblock(MEMBLOCK* block) {
    int valid = 0;
    if (MEMSYS_validaddress(block, sizeof(MEMFREE), 0) &&
        (block->tag == 0x4246 || block->tag == 0x4253)) {
        valid = 1;
    } else {
        sHeapError = kHeapErrorBadFreeLink;
    }
    return valid;
}

// Checks the marker and sentinel data associated with an allocator block.
int checksentinel(MEMBLOCK* block) {
    int valid = 0;
    if (block->tag == 0x4253) {
        if (block->classFlags & 0x8000) {
            valid = 1;
        } else {
            sHeapError = kHeapErrorBadSentinel;
        }
    } else if (block->tag == 0x4246) {
        if (block->classFlags & 0x4000) {
            MEMFREE* freeBlock = (MEMFREE*)block;
            valid = checkfreeblock(freeBlock->nextFree);
            if (valid) {
                valid = checkfreeblock(freeBlock->previousFree);
            }
        }
    } else if (block->tag == 0x424D) {
        if (block->classFlags & 0x2000) {
            if (GetBigEndian32((unsigned char*)(block + 1) + block->size) == 0x42454E44) {
                valid = 1;
            } else {
                sHeapError = kHeapErrorOverrun;
            }
        } else {
            valid = 1;
        }
    } else {
        sHeapError = kHeapErrorUnknownTag;
    }
    return valid;
}

// Checks that a block's immediate neighbors link back to it.
int checkblocklinks(MEMBLOCK* block) {
    int valid = 0;
    if (block) {
        if (block->tag == 0x4253) {
            if (block->classFlags & 0x8000) {
                valid = 1;
            } else {
                sHeapError = kHeapErrorBadSentinel;
            }
        } else if (block->tag == 0x4246) {
            if (block->classFlags & 0x4000) {
                MEMFREE* freeBlock = (MEMFREE*)block;
                valid = freeBlock->nextFree && freeBlock->nextFree->previousFree == freeBlock &&
                        freeBlock->previousFree && freeBlock->previousFree->nextFree == freeBlock;
                if (!valid) {
                    sHeapError = kHeapErrorBrokenLinks;
                }
            }
        } else if (block->tag == 0x424D) {
            valid = block->next && block->next->previous == block &&
                    block->previous && block->previous->next == block;
            if (!valid) {
                sHeapError = kHeapErrorBrokenLinks;
            }
        } else {
            sHeapError = kHeapErrorUnknownTag;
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
        sHeapError = kHeapErrorBadFreeList;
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
