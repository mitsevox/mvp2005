#include "memcard_memvectors.h"

namespace Realmc {

static EA::Allocator::IAllocator* gAllocator = 0;

// Installs the game allocator used for memory-card work buffers.
void SetMemAllocator(EA::Allocator::IAllocator* allocator) {
    gAllocator = allocator;
}

// Returns a memory-card work buffer to the installed allocator.
void FreeMemSize(void* memory, int size) {
    gAllocator->Free(memory, size);
}

}
