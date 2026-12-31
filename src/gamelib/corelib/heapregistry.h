#ifndef CORELIB_HEAPREGISTRY_H
#define CORELIB_HEAPREGISTRY_H

#include "realcore/realmem.h"

class cMemHeap;

// The memory class of the heap every allocation can fall back on.
const int MEMORY_DEFAULT_HEAP = 0x100;

// The largest block a pool hands out.
const unsigned int POOL_BLOCK_LIMIT = 0x2300;

extern int gPoolMemoryTag;

void* AllocateFromHeapSlot(int tag, const char* name, unsigned int size, int slot, int usePool);

// The three allocators of a pool do the same: they take blocks from one heap slot and never from
// its pool. This one is for the memory the pool cuts its blocks from.
class cPoolMemoryAllocator {
public:
    virtual void* Allocate(unsigned int size)
    {
        return AllocateFromHeapSlot(gPoolMemoryTag, "soa allocator NEW", size, mSlot, 0);
    }
    virtual void Free(void* block) { delete[] (char*)block; }

private:
    int mSlot; // 0x0
};

// For small blocks whose list has run out.
class cEmptyListAllocator {
public:
    virtual void* Allocate(unsigned int size)
    {
        return AllocateFromHeapSlot(gPoolMemoryTag, "soa allocator NEW", size, mSlot, 0);
    }
    virtual void Free(void* block) { delete[] (char*)block; }

private:
    int mSlot; // 0x0
};

// For blocks too large for a pool.
class cLargeBlockAllocator {
public:
    virtual void* Allocate(unsigned int size)
    {
        return AllocateFromHeapSlot(gPoolMemoryTag, "soa allocator NEW", size, mSlot, 0);
    }
    virtual void Free(void* block) { delete[] (char*)block; }

private:
    int mSlot; // 0x0
};

// EA's small object allocator ("soa allocator" in its allocations' name): free lists of blocks in
// a few sizes, all cut from one piece of memory. In progress.
class cAllocationPool {
private:
    // Finds the list whose blocks a size fits in.
    int FindListForSize(unsigned int size)
    {
        int list = 0;
        const unsigned int* blockSize = mBlockSize;
        while (size > blockSize[list]) {
            ++list;
        }
        return list;
    }

    // Takes a block from a heap slot when a size's list is empty, and tells which list it looked at.
    void* AllocateIfEmpty(unsigned int size, int list, volatile int& triedList)
    {
        void* freeBlock = mFree[list];
        triedList = list;
        if (!freeBlock) {
            ++mMisses[list];
            return mEmptyListAllocator.Allocate(size);
        }
        return 0;
    }

    // Each list's blocks lie together: finds the list by the place in the pool's memory.
    int FindList(unsigned int offset)
    {
        for (int list = 15; list > 0; --list) {
            if (mListEnd[list - 1] <= offset) {
                return list;
            }
        }
        return 0;
    }

public:
    int Contains(const void* block)
    {
        bool inside = (char*)block >= mMemory && (char*)block < mMemory + mMemorySize;
        return inside ? 1 : 0;
    }

    // Takes a block off the list for its size. A larger block, and one whose list has run out,
    // comes from a heap slot.
    void* Allocate(unsigned int size)
    {
        if (size > POOL_BLOCK_LIMIT) {
            return mLargeBlockAllocator.Allocate(size);
        }
        int odd = size & 3;
        if (odd) {
            size += 4 - odd;
        }
        // FAKEMATCH: volatile, so that the list's number stays on the stack over the call.
        volatile int triedList;
        void* block = AllocateIfEmpty(size, FindListForSize(size), triedList);
        if (!block) {
            int list = triedList;
            block = mFree[list];
            mFree[list] = *(void**)block;
        }
        return block;
    }

    // Puts a block back on the list for the part of the pool it lies in. A block from outside the
    // pool goes back to its heap.
    void Free(void* block)
    {
        if ((char*)block < mMemory || (char*)block >= mMemory + mMemorySize) {
            delete[] (char*)block;
            return;
        }
        int list = FindList((char*)block - mMemory);
        *(void**)block = mFree[list];
        mFree[list] = block;
    }

private:
    int mUnk000;                // 0x000
    unsigned int mBlockSize[16]; // 0x004 from the smallest
    char mPad044[0x40];         // 0x044 unresolved
    void* mFree[16];            // 0x084 each free block starts with the address of the next
    unsigned int mListEnd[16];  // 0x0C4 where each list's blocks end, from mMemory
    char* mMemory;              // 0x104
    unsigned int mMemorySize;   // 0x108
    char mPad10C[0xC0];         // 0x10C unresolved
    int mMisses[16];            // 0x1CC how often each list had run out
    int mUnk20C;                // 0x20C
    cPoolMemoryAllocator mMemoryAllocator;     // 0x210
    cEmptyListAllocator mEmptyListAllocator;   // 0x218
    cLargeBlockAllocator mLargeBlockAllocator; // 0x220
};

// In progress: the allocator's memory class selector and pool, as read by the registry lookups.
struct cHeapRegistryEntry {
    cMemHeap* mHeap;          // 0x00 opaque memory class selector
    char mPad04[4];           // 0x04 word between selector and pool, purpose unresolved
    cAllocationPool* mPool;  // 0x08
};

// The pool registry uses these three operations of its backing table. In progress: slot 2 is unresolved.
class cHeapRegistryTable {
public:
    virtual cHeapRegistryEntry* Get(int key);
    virtual void Slot2();
    virtual unsigned int GetCount();
    virtual unsigned int GetHeapCount();
};

// Registry prefix used to route small allocations to their heap pools. In progress.
class cHeapRegistry {
public:
    virtual ~cHeapRegistry() {}

    cAllocationPool* GetPool(int index);
    unsigned int GetPoolLimit(int index);
    int GetKey(int index);
    int FindSlot(int key);
    cMemHeap* GetHeap(int index);
    int FindHeapSlot(cMemHeap* heap);
    cAllocationPool* FindPool(const void* block);

private:
    unsigned int mPoolState;    // 0x00 nonzero when pooling is active
    char mPad04[8];             // 0x04 unresolved
    unsigned int mCount;        // 0x0C how many keys can have a pool
    int* mKeys;                 // 0x10
    char mPad14[4];             // 0x14 word between keys and table, purpose unresolved
    cHeapRegistryTable* mTable; // 0x18
};

extern cHeapRegistry* gHeapRegistry;

cHeapRegistry* GetHeapRegistry();

// Tells whether the game set up pools for its heaps.
inline int HasHeapRegistry()
{
    return gHeapRegistry ? 1 : 0;
}

// An object that owns an array. In progress: only its destructor is left in this build.
class Unk80377798 {
public:
    virtual ~Unk80377798();

private:
    char mPad00[0x10];          // 0x00 unresolved
    int* mUnk10;                // 0x10
    int mUnk14;                 // 0x14
};

#endif
