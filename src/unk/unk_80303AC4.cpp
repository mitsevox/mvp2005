#include "realcore/realmem.h"
#include "unk/platformruntime.h"

// Allocates and marks the requested range before returning it to the render device.
extern "C" void* AllocateRenderMemory(unsigned int size, const char* name)
{
    void* memory = MEM_alloc(name, size, 0);
    MEM_fill(memory, 0xCC55CC55u, size);
    return memory;
}

// Marks the full allocation before releasing it, using the size stored by the memory manager.
extern "C" void FreeRenderMemory(void* memory, unsigned int)
{
    MEM_fill(memory, 0xDD55DD55u, MEM_getblocksize(memory));
    MEM_free(memory);
}

// Unblanks the video output and waits for the change to take effect.
extern "C" void UnblankVideoAndWait()
{
    VISetBlack(0);
    VIFlush();
    VIWaitForRetrace();
}
