// Makes the first heap, in the memory that the system leaves free.
#include "memalloc.h"

#include <dolphin/os/OSAlloc.h>

extern "C" int MEM_initadr(void* address, int size);

void MEM_exit();

int MEM_getarenasize();

void MEM_initosheap();

// Builds the default memory class over an OS heap allocation.
int MEM_initheap(int size) {
    int result = 0;
    REAL_addexit(MEM_exit);
    MEM_initosheap();
    void* memory = OSAlloc(size);
    if (memory) {
        result = MEM_initadr(memory, size);
        memclass[0]->arena = memory;
    }
    return result;
}

// Gives the default memory class the remaining arena capacity.
int MEM_initarena() {
    return MEM_initheap(MEM_getarenasize());
}

// Defines the default RAM heap over the caller's memory arena.
extern "C" int MEM_initadr(void* address, int size) {
    return MEMCLASS_create(0, "RAM", address, size, 32, 32, 0, 0, 0, 1);
}
