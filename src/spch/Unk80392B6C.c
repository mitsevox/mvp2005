/* The allocation adapters share the host callbacks across speech objects. */
#include "spch.h"

/* Installs the allocator and deallocator as a pair. */
void SPCH_SetMemoryCallbacks(SPCHAllocateCallback allocate, SPCHReleaseCallback release) {
    lbl_806243E0 = allocate;
    lbl_806243E4 = release;
}

/* Reports allocation failure until the host supplies its heap callback. */
void *iSPCH_MemAlloc(unsigned int size) {
    void *memory = 0;
    if (lbl_806243E0 != 0) {
        memory = lbl_806243E0(size);
    }
    return memory;
}

/* Release an allocation through the host heap when that hook is installed. */
void iSPCH_MemFree(void *memory) {
    if (lbl_806243E4 != 0) {
        lbl_806243E4(memory);
    }
}
