#include "memalloc.h"

extern int lbl_806EEA00;

// Checks that a free-list link points to a block or sentinel in memory.
int checkfreeblock(MEMBLOCK* block) {
    int valid = 0;
    if (MEMSYS_validaddress(block, sizeof(MEMFREE), 0) &&
        (block->tag == 0x4246 || block->tag == 0x4253)) {
        valid = 1;
    } else {
        lbl_806EEA00 = 1;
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
            lbl_806EEA00 = 2;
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
            const unsigned char* end = (const unsigned char*)block + block->size;
            unsigned int marker = ((unsigned int)end[sizeof(MEMBLOCK)] << 24) |
                                  ((unsigned int)end[sizeof(MEMBLOCK) + 1] << 16) |
                                  ((unsigned int)end[sizeof(MEMBLOCK) + 2] << 8) |
                                  end[sizeof(MEMBLOCK) + 3];
            if (marker == 0x42454E44) {
                valid = 1;
            } else {
                lbl_806EEA00 = 3;
            }
        } else {
            valid = 1;
        }
    } else {
        lbl_806EEA00 = 4;
    }
    return valid;
}
