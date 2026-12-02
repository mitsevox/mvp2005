#include "memalloc.h"

typedef void (*MEMPRINT)(const char*, ...);

void MEM_printblockline(const char* format, ...);
void MEM_dumpclass(int memoryClass, const char* format, MEMPRINT print);

// Prints a heap's block information using the regular diagnostic columns.
void MEM_printclass(int memoryClass) {
    MEM_dumpclass(memoryClass, "%-34.34s %08lx %11lu %11lu %04x %04x %3s %s", MEM_printblockline);
}

// Prints block information for the currently selected memory class.
void MEM_printdefaultclass() {
    MEM_printclass(mb_default);
}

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
