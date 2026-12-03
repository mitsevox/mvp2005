// The decoder's C allocation entry points share the VP6 heap.
#include "duck_mem.h"

// Allocate decoder storage from the selected heap.
void *duck_malloc(int size, int unused)
{
    return Alloc__3Vp6i(size);
}

// Return decoder storage to the selected heap.
void duck_free(void *buffer)
{
    Free__3Vp6Pv(buffer);
}
