// The memory that the system leaves free.
#include "memalloc.h"

#include <dolphin/os.h>
#include <dolphin/os/OSAlloc.h>

static int sArenaReserve = 0x2000; // The bytes that MEM_getarenasize holds back.
static int sHeapInstalled = 0;

// Reports the arena space left after alignment and the arena reserve.
int MEM_getarenasize() {
    int size;
    if (sHeapInstalled) {
        size = 0;
    } else {
        char* low = (char*)OSGetArenaLo();
        char* high = (char*)OSGetArenaHi();
        low = (char*)OSRoundUp32B(low);
        high = (char*)OSRoundDown32B(high);
        size = high - low - sArenaReserve;
    }
    return size;
}

// Installs the OS allocation heap over the remaining arena the first time it is used.
void MEM_initosheap() {
    if (!sHeapInstalled) {
        sHeapInstalled = 1;
        void* low = OSGetArenaLo();
        void* high = OSGetArenaHi();
        low = OSInitAlloc(low, high, 1);
        high = (void*)OSRoundDown32B(high);
        OSSetArenaLo(low);
        OSSetCurrentHeap(OSCreateHeap((void*)OSRoundUp32B(low), high));
        OSSetArenaLo(high);
    }
}
