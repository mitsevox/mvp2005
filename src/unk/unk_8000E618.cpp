#include "unk/platformruntime.h"
#include "common/ai/general/basedirections.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

extern "C" void RecordVirtualPageFault(unsigned long virtualAddress, unsigned long physicalAddress,
    unsigned long pageNumber, unsigned long missLatency, int swappedOut);
extern ArchiveMemoryClass* lbl_806164C0;
extern const char lbl_805A430C[];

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
    if (!lbl_806164C0) {
        lbl_806164C0 = new (static_cast<cMemHeap*>(0)) ArchiveMemoryClass;
        VMAlloc(0x7E000000, 0x800000);
        lbl_806164C0->mClassId = MEMCLASS_findunused();
        MEMCLASS_create(lbl_806164C0->mClassId, lbl_805A430C,
            reinterpret_cast<void*>(0x7E000000), 0x800000, 32, 32, 0, 0, 0, 1);
    }
    return lbl_806164C0;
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

extern int lbl_8061E9F4;
extern unsigned int lbl_806164C4;
extern int lbl_806164C8;
extern int lbl_806164CC;
extern int lbl_806164D0;
extern int lbl_806164D4;
extern int lbl_806164D8[4];

// Accumulates paging time and snapshots the fault count when the frame advances.
extern "C" void RecordVirtualPageFault(unsigned long, unsigned long, unsigned long,
    unsigned long missLatency, int)
{
    int frame = lbl_8061E9F4;
    lbl_806164C4 += missLatency;
    int totalFaults = ++lbl_806164C8;
    if (frame > lbl_806164CC) {
        int frameFaults = totalFaults - lbl_806164D8[0];
        lbl_806164D0 = frameFaults;
        if (frameFaults > 10)
            ++lbl_806164D4;
        lbl_806164D8[0] = totalFaults;
        lbl_806164CC = frame;
    }
}
