#include "memalloc.h"

// Returns the extra bytes included in a block request for the selected heap.
int MEM_getblockoverhead(const void*, int memoryClass) {
    return memclass[memoryClass & 63]->blockOverhead;
}
