// The UEFA build places these allocation routines in allocator.cpp.
// The preceding retail function at 0x803958FC has unresolved ownership.
#include <Allocator/iallocator.h>
#include <stdlib.h>

namespace Vp6 {

static EA::Allocator::IAllocator *sAllocator = 0;

// Supply the allocator for decoder buffers. A null allocator selects the C heap.
void SetAllocator(EA::Allocator::IAllocator *allocator)
{
    sAllocator = allocator;
}

// Allocate a decoder buffer from the selected heap.
void *Alloc(int size)
{
    void *buffer;
    if (sAllocator == 0) {
        buffer = malloc(size);
    } else {
        buffer = sAllocator->Alloc(size, NULLALLOCTVP);
    }
    return buffer;
}

// Return a decoder buffer to the selected heap.
void Free(void *buffer)
{
    if (sAllocator != 0) {
        sAllocator->Free(buffer, 0);
    } else {
        free(buffer);
    }
}

}
