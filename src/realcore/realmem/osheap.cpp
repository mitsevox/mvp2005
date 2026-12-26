// The memory that the system leaves free.
#include "memalloc.h"

#include <dolphin/os.h>
#include <dolphin/os/OSAlloc.h>

extern int lbl_806EEA08;

extern int lbl_806EEA0C;

// Reports the arena space left after alignment and the arena reserve.
int MEM_getarenasize() {
    int size;
    if (lbl_806EEA0C) {
        size = 0;
    } else {
        char* low = (char*)OSGetArenaLo();
        char* high = (char*)OSGetArenaHi();
        low = (char*)OSRoundUp32B(low);
        high = (char*)OSRoundDown32B(high);
        size = high - low - lbl_806EEA08;
    }
    return size;
}

// Installs the OS allocation heap over the remaining arena the first time it is used.
void MEM_initosheap() {
    if (!lbl_806EEA0C) {
        lbl_806EEA0C = 1;
        void* low = OSGetArenaLo();
        void* high = OSGetArenaHi();
        low = OSInitAlloc(low, high, 1);
        high = (void*)OSRoundDown32B(high);
        OSSetArenaLo(low);
        OSSetCurrentHeap(OSCreateHeap((void*)OSRoundUp32B(low), high));
        OSSetArenaLo(high);
    }
}
