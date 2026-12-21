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

// Reads a big-endian word from any address.
inline unsigned int GetBigEndian32(const unsigned char* data) {
    return (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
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
            if (GetBigEndian32((unsigned char*)(block + 1) + block->size) == 0x42454E44) {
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
