#ifndef UNK_PLATFORM_RUNTIME_H
#define UNK_PLATFORM_RUNTIME_H

// Native controller samples have a 12-byte stride. Only the button and error fields are needed here.
struct PlatformPadStatus {
    unsigned short buttons;
    unsigned char mUnknown02[8];
    signed char error;
    unsigned char mUnknown0B;
};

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
void OSResetSystem(int reset, unsigned long resetCode, int forceMenu);
int OSGetResetSwitchState();
unsigned long OSGetResetCode();
unsigned long OSGetProgressiveMode();
void OSSetProgressiveMode(unsigned long on);
long DVDGetDriveStatus();
void PADControlMotor(long channel, unsigned long command);
unsigned long PADRead(PlatformPadStatus* samples);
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
extern "C" int PollPlatformResetAndDrive(int, int);

#endif
