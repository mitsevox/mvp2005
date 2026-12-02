#include "memalloc.h"

#include <dolphin/os/OSAlloc.h>

extern "C" int MEM_initadr(void* address, int size);
void MEM_exit();
int MEM_getarenasize();
void MEM_initosheap();

// Releases allocated blocks in a class until it reaches the end or a release fails.
extern "C" int MEMCLASS_purge(int memoryClass) {
    int result = 1;
    MEMBLOCK* block = memclass[memoryClass & 63]->first;
    while (block && result) {
        if (!(block->classFlags & 0xC000)) {
            result = MEM_free(block + 1);
        }
        block = block->next;
    }
    return result;
}

// Finds the lowest unused registry slot above the two reserved slots.
int MEMCLASS_findunused() {
    int index = 2;
    if (memclass[index]) {
        MEMCLASS** slot = &memclass[index];
        do {
            if (++index >= 64) {
                return index;
            }
        } while (*++slot);
    }
    return index;
}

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
