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
void OSReport(const char* message, ...);
void OSPanic(const char* file, int line, const char* message, ...);
int OSEnableInterrupts();
int OSGetResetSwitchState();
unsigned long OSGetProgressiveMode();
unsigned long OSGetResetCode();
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

struct FONT;

// The font that is built into the game, for text before any file is loaded: its letters and the font.
FONT* GetDebugFontData();
FONT* GetDebugFont();
void CreateDebugFont();

// The existing polling ABI takes two unused argument words.
extern "C" int PollPlatformResetAndDrive(int, int);

// Prints formatted text on the diagnostic screen at a character position.
extern "C" void PrintActiveVideoFrameBuffer(short column, short row, const char* format, ...);

// Free memory in each of the game's heaps, in KiB (debug_all.cpp).
extern "C" {
unsigned int GetDefaultHeapFreeKiB();
unsigned int GetDefaultHeapLargestFreeBlockKiB();
unsigned int GetMainHeapFreeKiB();
unsigned int GetMainHeapLargestFreeBlockKiB();
unsigned int GetFrontendHeapFreeKiB();
unsigned int GetFrontendHeapLargestFreeBlockKiB();
}

#endif
