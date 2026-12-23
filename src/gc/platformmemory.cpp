// The game's memory at the start: the arena, the functions that other libraries allocate with, and the
// progressive-scan setting of the TV picture.
#include "unk/platformruntime.h"
#include "common/ai/general/basedirections.h"
#include "realcore/realmem.h"
#include <dolphin/os/OSReset.h>
#include <dolphin/pad.h>
#include <stdlib.h>

extern "C" void InitializeVirtualMemory();
extern "C" int ReportDebugMessage(const char* format, ...);
extern int MEM_initarena();
extern "C" int MEM_free(void* pointer);
extern "C" void* AllocatePlatformMemory(int length);
extern "C" int FreePlatformMemory(void* allocation);

extern void* (*gPlatformAllocate)(int size);
extern int (*gPlatformFree)(void* allocation);
extern int gProgressiveMode;

// Initializes the arena and publishes the allocator callbacks before reporting available memory.
extern "C" void InitializePlatformMemory()
{
    InitializeVirtualMemory();
    ReportDebugMessage("MEM_init\n");
    MEM_initarena();
    gPlatformAllocate = AllocatePlatformMemory;
    gPlatformFree = FreePlatformMemory;
    int bytes = MEM_totalunused(0);
    ReportDebugMessage("Memory initialized: Mempool is %d bytes (%dKb)", bytes, bytes / 1024);
}

// Enables the progressive-mode request on compatible video hardware with a saved setting or held B.
extern "C" void CheckBootProgressiveMode()
{
    if (static_cast<long>(OSGetResetCode()) >= 0) {
        if (VIGetDTVStatus() != 1)
            OSSetProgressiveMode(0);
        unsigned long capable = VIGetDTVStatus();
        if (capable == 1) {
            if (OSGetProgressiveMode()) {
                gProgressiveMode = capable;
            } else {
                PADStatus pads[PAD_MAX_CONTROLLERS];
                PADRead(pads);
                for (int channel = 0; channel < PAD_MAX_CONTROLLERS; ++channel) {
                    if (!pads[channel].err && (pads[channel].button & PAD_BUTTON_B))
                        gProgressiveMode = 1;
                }
            }
        }
    }
}

// The platform allocation callback uses the original default arena.
extern "C" void* AllocatePlatformMemory(int length)
{
    return MEM_alloc("ProDGRegisteredMEM_alloc allocation", length, 0x100);
}

// Forwards releases from the platform callback to RealMem.
extern "C" int FreePlatformMemory(void* allocation)
{
    return MEM_free(allocation);
}

// C-library allocations use the same arena with their own allocation tag.
extern "C" void* malloc(size_t length)
{
    return MEM_alloc("GC malloc() allocation", length, 0x100);
}
