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

extern void* (*lbl_806EEB30)(int size);
extern int (*lbl_806EEB34)(void* allocation);
extern int lbl_806164B8[2];
extern const char lbl_805A4014[];
extern const char lbl_805A4038[];
extern const char lbl_805A4050[];
extern const char lbl_805A405C[];

// Initializes the arena and publishes the allocator callbacks before reporting available memory.
extern "C" void InitializePlatformMemory()
{
    InitializeVirtualMemory();
    ReportDebugMessage(lbl_805A4050);
    MEM_initarena();
    lbl_806EEB30 = AllocatePlatformMemory;
    lbl_806EEB34 = FreePlatformMemory;
    int bytes = MEM_totalunused(0);
    ReportDebugMessage(lbl_805A405C, bytes, bytes / 1024);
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
                lbl_806164B8[0] = capable;
            } else {
                PADStatus pads[PAD_MAX_CONTROLLERS];
                PADRead(pads);
                for (int channel = 0; channel < PAD_MAX_CONTROLLERS; ++channel) {
                    if (!pads[channel].err && (pads[channel].button & PAD_BUTTON_B))
                        lbl_806164B8[0] = 1;
                }
            }
        }
    }
}

// The platform allocation callback uses the original default arena.
extern "C" void* AllocatePlatformMemory(int length)
{
    return MEM_alloc(lbl_805A4014, length, 0x100);
}

// Forwards releases from the platform callback to RealMem.
extern "C" int FreePlatformMemory(void* allocation)
{
    return MEM_free(allocation);
}

// C-library allocations use the same arena with their own allocation tag.
extern "C" void* malloc(size_t length)
{
    return MEM_alloc(lbl_805A4038, length, 0x100);
}
