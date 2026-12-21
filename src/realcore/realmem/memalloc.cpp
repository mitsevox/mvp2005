#include "memalloc.h"

MEMHOOKS gMemHooks;

// Forwards an allocation with caller-specified alignment and offset.
extern "C" void* MEM_allocalign(const char* name, int size, int alignment, int offset,
                                int memoryClass) {
    return MEM_allocaligna(name, size, alignment, offset, memoryClass, true);
}

// Requests a named allocation using the selected heap's alignment.
extern "C" void* MEM_alloc(const char* name, int size, int memoryClass) {
    return MEM_allocaligna(name, size, 0, 0, memoryClass, true);
}

// Issues a named request with the alternate mode argument.
extern "C" void* MEM_allocz(const char* name, int size, int memoryClass) {
    return MEM_allocaligna(name, size, 0, 0, memoryClass, false);
}

// Issues an unnamed size request on the default heap.
extern "C" void* MEM_allocsize(int size) {
    return MEM_allocaligna(0, size, 0, 0, 0, true);
}
