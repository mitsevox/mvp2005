#ifndef CORELIB_HEAPREGISTRY_H
#define CORELIB_HEAPREGISTRY_H

class cAllocationPool;
class cHeapRegistryTable;
class cMemHeap;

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
