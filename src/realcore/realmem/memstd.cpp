// What a block of memory is: its size, its name and the text behind it.
#include "memalloc.h"
#include "realcore/realsystem/printstr.h"

#include <dolphin/os/OSAlloc.h>
#include <stdio.h>

const char* MEM_getblocktrailertext(const void* pointer);

// Reads the size field of the allocation's block header.
int MEM_getblocksize(const void* pointer) {
    return (((const MEMBLOCK*)pointer) - 1)->size;
}

// This build supplies no name for the allocated block.
const char* MEM_getblockname(const void*) {
    return 0;
}

// Reads the optional diagnostic string pointer from the block trailer.
const char* MEM_getblocktrailertext(const void* pointer) {
    const MEMBLOCK* block = ((const MEMBLOCK*)pointer) - 1;
    const char* text = 0;
    if (block->classFlags & 0x800) {
        const char* trailer = (const char*)pointer + block->size;
        text = *(const char* const*)(trailer + sizeof(void*));
    }
    return text;
}
