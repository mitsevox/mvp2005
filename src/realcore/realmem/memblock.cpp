#include "memalloc.h"

// Initializes the header and returns the allocation size including the header.
int MEM_initblock(MEMBLOCK* block, const char*, int size, int, unsigned short tag,
                  int classFlags, MEMBLOCK* next, MEMBLOCK* previous) {
    block->tag = tag;
    block->classFlags = classFlags;
    block->size = size;
    block->previous = previous;
    block->next = next;
    return size + sizeof(*block);
}
