// The memory the speech library uses, which it takes from the game.
#include "spch.h"

// Gives the library the game's routines for allocating and releasing memory.
void SPCH_SetMemoryCallbacks(SPCHAllocateCallback allocate, SPCHReleaseCallback release) {
    gSpchAllocate = allocate;
    gSpchRelease = release;
}

// Allocates memory through the game. Fails until the game has given its routine.
void* iSPCH_MemAlloc(unsigned int size) {
    void* memory = 0;
    if (gSpchAllocate != 0) {
        memory = gSpchAllocate(size);
    }
    return memory;
}

// Gives memory back to the game.
void iSPCH_MemFree(void* memory) {
    if (gSpchRelease != 0) {
        gSpchRelease(memory);
    }
}
