#include "memalloc.h"

// Finds the largest free block meeting the requested minimum, starting at the selected end.
MEMBLOCK* FREE_findlargest(MEMCLASS* heap, int minimum, int backwards) {
    MEMFREE* block = &heap->freeList;
    MEMBLOCK* largest = 0;
    if (--minimum < 0) {
        minimum = 0;
    }
    if (!backwards) {
        for (;;) {
            block = block->nextFree;
            if (block->size - (int)sizeof(MEMBLOCK) > minimum) {
                if (block->tag == 0x4253) {
                    break;
                }
                largest = block;
                minimum = largest->size - sizeof(MEMBLOCK);
            }
        }
    } else {
        for (;;) {
            block = block->previousFree;
            if (block->size - (int)sizeof(MEMBLOCK) > minimum) {
                if (block->tag == 0x4253) {
                    break;
                }
                largest = block;
                minimum = largest->size - sizeof(MEMBLOCK);
            }
        }
    }
    return largest;
}

// Finds the first free block with room for the request and its alignment padding.
MEMBLOCK* FREE_find(MEMCLASS* heap, int size, int backwards, int offset, unsigned int mask,
                   int& padding) {
    MEMFREE* block = &heap->freeList;
    unsigned int position;
    int extra;
    if (!backwards) {
        do {
            block = block->nextFree;
            position = (unsigned int)block + offset;
            extra = ((mask & ~position) + 1) & mask;
        } while (size + extra > block->size);
    } else {
        do {
            block = block->previousFree;
            position = (unsigned int)block + (block->size + offset);
            extra = position & mask;
        } while (size + extra > block->size);
    }
    if (block->tag == 0x4253) {
        block = 0;
    }
    padding = extra;
    return block;
}

// Sums usable free bytes along the selected direction through the free list.
int FREE_gettotalfree(MEMCLASS* heap, int backwards) {
    MEMFREE* block = &heap->freeList;
    int size = 0;
    if (!backwards) {
        for (block = block->nextFree; block->tag != 0x4253; block = block->nextFree) {
            size += block->size - sizeof(MEMBLOCK);
        }
    } else {
        for (block = block->previousFree; block->tag != 0x4253; block = block->previousFree) {
            size += block->size - sizeof(MEMBLOCK);
        }
    }
    return size;
}

// Inserts a block into the address-ordered free list of its heap.
void FREE_add(MEMCLASS* heap, MEMBLOCK* block) {
    MEMFREE* freeBlock = (MEMFREE*)block;
    MEMFREE* after = &heap->freeList;
    MEMFREE* before = after;
    int size = (char*)block->next - (char*)block;
    char* middle = (char*)after->nextFree + ((char*)after->previousFree - (char*)after->nextFree) / 2;
    if ((char*)block > middle) {
        do {
            before = before->previousFree;
        } while (block < before);
        after = before->nextFree;
    } else {
        do {
            after = after->nextFree;
        } while (block > after);
        before = after->previousFree;
    }
    block->size = size;
    freeBlock->nextFree = after;
    freeBlock->previousFree = before;
    before->nextFree = freeBlock;
    after->previousFree = freeBlock;
    block->tag = 0x4246;
    block->classFlags |= 0x4000;
}

// Unlinks a block from the free list and clears its free flag.
void FREE_remove(MEMBLOCK* block) {
    MEMFREE* freeBlock = (MEMFREE*)block;
    MEMFREE* before = freeBlock->previousFree;
    MEMFREE* after = freeBlock->nextFree;
    before->nextFree = after;
    after->previousFree = before;
    block->tag = 0x424F;
    block->classFlags &= ~0x4000;
}
