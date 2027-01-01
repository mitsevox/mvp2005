// The memory of the sound event system: a heap of its own, which the event system and the speech library use.
// The file's name is ours.
#include "common/audio/audio.h"

#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

cMVPCsisAllocator* gCsisAllocator = 0;
// Nothing in the game reads it.
int gUnusedCsisWord = 0;

// Gives the speech library memory from the sound event system's heap.
void* AllocCsis(unsigned int size)
{
    cMVPCsisAllocator* allocator = cMVPCsisAllocator::Get();
    if (allocator) {
        return allocator->Alloc(size, NULLALLOCTVP);
    }
    return 0;
}

// Frees memory from the same heap.
void FreeCsis(void* block)
{
    cMVPCsisAllocator* allocator = cMVPCsisAllocator::Get();
    if (allocator) {
        allocator->Free(block, 0);
    }
}

// Takes the memory from the allocator's own heap. The flags are not used.
void* cMVPCsisAllocator::Alloc(size_t size, const EA::TagValuePair& flags)
{
    return new ((cMemHeap*)mMemoryClass) char[size];
}

// The memory class finds the size itself.
void cMVPCsisAllocator::Free(void* block, size_t size)
{
    if (block) {
        delete[] (char*)block;
    }
}

// The allocator does not count its users.
int cMVPCsisAllocator::AddRef()
{
    return 0;
}

// Does not free the allocator; only Destroy does.
int cMVPCsisAllocator::Release()
{
    return 0;
}

// The heap is a memory class of its own, inside one block of the main heap.
cMVPCsisAllocator::cMVPCsisAllocator()
{
    mpPool = new ((cMemHeap*)0) char[0x6400];
    mMemoryClass = MEMCLASS_findunused();
    MEMCLASS_create(mMemoryClass, "cMVPCsisAllocator", mpPool, 0x6400, 4, 4, 0, 0, 0, 1);
}

// Gives the heap and its block back.
cMVPCsisAllocator::~cMVPCsisAllocator()
{
    MEMCLASS_remove(mMemoryClass);
    if (mpPool) {
        delete[] (char*)mpPool;
    }
    gCsisAllocator = 0;
}

// The allocator is made the first time something asks for it.
cMVPCsisAllocator* cMVPCsisAllocator::Get()
{
    if (!gCsisAllocator) {
        gCsisAllocator = new ((cMemHeap*)0) cMVPCsisAllocator;
    }
    return gCsisAllocator;
}

// Deletes the allocator, if there is one.
void cMVPCsisAllocator::Destroy()
{
    if (gCsisAllocator) {
        delete gCsisAllocator;
    }
}
