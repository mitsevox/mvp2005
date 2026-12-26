// The memory functions that the decoder's C files call. They share the VP6 heap.
#include "duck_mem.h"

#include "allocator.h"

// Allocate decoder storage from the selected heap.
void *duck_malloc(int size, int)
{
    return Vp6::Alloc(size);
}

// Return decoder storage to the selected heap.
void duck_free(void *buffer)
{
    Vp6::Free(buffer);
}
