#include "memcard_memvectors.h"

namespace Realmc {

static EA::Allocator::IAllocator* gAllocator = 0;

// Installs the game allocator used for memory-card work buffers.
void SetMemAllocator(EA::Allocator::IAllocator* allocator) {
    gAllocator = allocator;
}

// Tags each work buffer with its name and requested alignment for the game allocator.
void* AllocateMemSize(const char* name, int size, int alignment, int, int) {
    EA::TagValuePair nameTag(EA::Allocator::ATT_NAME, 0);
    nameTag.mValue.mPointer = name;
    EA::TagValuePair alignmentTag(EA::Allocator::ATT_ALIGNMENT, alignment);
    alignmentTag.mNext = &nameTag;
    return gAllocator->Alloc(size, alignmentTag);
}

// Returns a memory-card work buffer to the installed allocator.
void FreeMemSize(void* memory, int size) {
    gAllocator->Free(memory, size);
}

}
