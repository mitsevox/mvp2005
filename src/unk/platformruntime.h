#ifndef UNK_PLATFORM_RUNTIME_H
#define UNK_PLATFORM_RUNTIME_H

typedef void (*PlatformPageStatsCallback)(unsigned long virtualAddress, unsigned long physicalAddress,
    unsigned long pageNumber, unsigned long missLatency, int swappedOut);

// SDK entry points used by the platform units built with the ProDG include set.
extern "C" {
void GXAbortFrame();
void GXDrawDone();
void VISetBlack(int black);
void VIFlush();
void VIWaitForRetrace();
void VISetNextFrameBuffer(void* buffer);
unsigned long VIGetDTVStatus();
int OSGetResetSwitchState();
unsigned long OSGetProgressiveMode();
void OSSetProgressiveMode(unsigned long on);
long DVDGetDriveStatus();
void SISetSamplingRate(unsigned long milliseconds);
void VMInit(unsigned long mramSize, unsigned long aramStart, unsigned long aramSize);
void VMSetLogStatsCallback(PlatformPageStatsCallback callback);
int VMAlloc(unsigned long virtualAddress, unsigned long size);
void VMStoreAllPages();
}

struct ArchiveMemoryClass {
    ArchiveMemoryClass();

    int mClassId;
};

extern "C" ArchiveMemoryClass* GetArchiveMemoryClass();
extern "C" int GetArchiveMemoryClassId(const ArchiveMemoryClass* holder);

extern "C" int GetPlatformPollingGate();

// The existing polling ABI takes two unused argument words.
extern "C" int PollPlatformResetAndDrive(int, int);

extern "C" void fn_8000C674(int x, int y, const char* format, ...);

#endif
