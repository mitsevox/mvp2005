// The memory that the game keeps in the audio RAM and reads through pages in main memory.
#include "common/main/tp.h"
#include "unk/platformruntime.h"
#include "common/ai/general/basedirections.h"
#include "common/assetmanager/framecount.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

extern "C" void RecordVirtualPageFault(unsigned long virtualAddress, unsigned long physicalAddress,
    unsigned long pageNumber, unsigned long missLatency, int swappedOut);

// The memory class of the audio RAM, once something has asked for it.
ArchiveMemoryClass* gArchiveMemoryClass = 0;

// The memory-class selector is assigned when the virtual arena is created.
ArchiveMemoryClass::ArchiveMemoryClass() : mClassId(0)
{
}

// Reserves the main-memory paging buffer and the backing range in ARAM.
extern "C" void InitializeVirtualMemory()
{
    VMInit(0x100000, 0x800000, 0x800000);
    VMSetLogStatsCallback(RecordVirtualPageFault);
}

// Creates the VM-backed archive arena on the first request.
extern "C" ArchiveMemoryClass* GetArchiveMemoryClass()
{
    if (!gArchiveMemoryClass) {
        gArchiveMemoryClass = new (static_cast<cMemHeap*>(0)) ArchiveMemoryClass;
        VMAlloc(0x7E000000, 0x800000);
        gArchiveMemoryClass->mClassId = MEMCLASS_findunused();
        MEMCLASS_create(gArchiveMemoryClass->mClassId, "virtual memory",
            reinterpret_cast<void*>(0x7E000000), 0x800000, 32, 32, 0, 0, 0, 1);
    }
    return gArchiveMemoryClass;
}

// Returns the selector assigned to the archive memory class.
extern "C" int GetArchiveMemoryClassId(const ArchiveMemoryClass* holder)
{
    return holder->mClassId;
}

// Stores dirty virtual pages in their backing memory.
extern "C" void FlushVirtualMemoryPages()
{
    VMStoreAllPages();
}

// The time spent on loading pages, in all.
unsigned int gPageFaultTime = 0;
// How many pages were loaded, in all.
int gPageFaultCount = 0;
// The frame of the last closed count.
int gPageFaultFrame = 0;
// How many pages that count had. Nothing else reads it.
int gFramePageFaults = 0;
// How many counts were over 10.
int gFramesOverFaultLimit = 0;
// The value of gPageFaultCount at the last closed count.
int gPageFaultsBeforeFrame = 0;

// Accumulates paging time and snapshots the fault count when the frame advances.
extern "C" void RecordVirtualPageFault(unsigned long, unsigned long, unsigned long,
    unsigned long missLatency, int)
{
    int frame = gFrameCount;
    gPageFaultTime += missLatency;
    int totalFaults = ++gPageFaultCount;
    if (frame > gPageFaultFrame) {
        int frameFaults = totalFaults - gPageFaultsBeforeFrame;
        gFramePageFaults = frameFaults;
        if (frameFaults > 10)
            ++gFramesOverFaultLimit;
        gPageFaultsBeforeFrame = totalFaults;
        gPageFaultFrame = frame;
    }
}
