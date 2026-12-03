#ifndef CORELIB_HEAPREGISTRY_H
#define CORELIB_HEAPREGISTRY_H

class cAllocationPool;
class cMemHeap;

struct cHeapRegistryEntry {
    cMemHeap* mHeap;
    char mPad04[4];
    cAllocationPool* mPool;
};

// The pool registry uses these three operations of its backing table.
class cHeapRegistryTable {
public:
    virtual cHeapRegistryEntry* Get(int key);
    virtual void Slot2();
    virtual unsigned int GetCount();
    virtual unsigned int GetHeapCount();
};

// Registry prefix used to route small allocations to their heap pools.
class cHeapRegistry {
public:
    cAllocationPool* GetPool(int index);
    unsigned int GetPoolLimit(int index);
    int GetKey(int index);
    int FindSlot(int key);
    cMemHeap* GetHeap(int index);
    int FindHeapSlot(cMemHeap* heap);

private:
    unsigned int mPoolState;
    char mPad04[0xC];
    int* mKeys;
    char mPad14[4];
    cHeapRegistryTable* mTable;
};

#endif
