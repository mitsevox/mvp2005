#ifndef CORELIB_HEAPREGISTRY_H
#define CORELIB_HEAPREGISTRY_H

class cAllocationPool;
class cMemHeap;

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
    cAllocationPool* GetPool(int index);
    unsigned int GetPoolLimit(int index);
    int GetKey(int index);
    int FindSlot(int key);
    cMemHeap* GetHeap(int index);
    int FindHeapSlot(cMemHeap* heap);

private:
    unsigned int mPoolState;    // 0x00 nonzero when pooling is active
    char mPad04[0xC];           // 0x04..0x0F between pool state and keys, layout unresolved
    int* mKeys;                 // 0x10
    char mPad14[4];             // 0x14 word between keys and table, purpose unresolved
    cHeapRegistryTable* mTable; // 0x18
};

#endif
