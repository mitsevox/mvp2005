#include "memalloc.h"

// Initializes the header and returns the allocation size including the header.
int MEM_initblock(MEMBLOCK* block, const char*, int size, int, unsigned short tag,
                  int classFlags, MEMBLOCK* previous, MEMBLOCK* next) {
    block->tag = tag;
    block->classFlags = classFlags;
    block->size = size;
    block->next = next;
    block->previous = previous;
    return size + sizeof(*block);
}
