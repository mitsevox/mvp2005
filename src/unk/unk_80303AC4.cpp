#include "realcore/realmem.h"

// Allocates and marks the requested range before returning it to the render device.
extern "C" void* AllocateRenderMemory(unsigned int size, const char* name)
{
    void* memory = MEM_alloc(name, size, 0);
    MEM_fill(memory, 0xCC55CC55u, size);
    return memory;
}

// Marks the full allocation before releasing it, using the size stored by the memory manager.
extern "C" void FreeRenderMemory(void* memory, unsigned int)
{
    MEM_fill(memory, 0xDD55DD55u, MEM_getblocksize(memory));
    MEM_free(memory);
}

#include "gamelib/gamelib.h"
#include "native_render_model.h"

extern cRenderClientPool* lbl_8061FF44;
extern cSharedRenderClient* lbl_8061FF74;

// Allocates the shared client on first use.
extern "C" void EnsureSharedRenderClient()
{
    if (!lbl_8061FF74) {
        lbl_8061FF74 = new ((cMemHeap*)0) cSharedRenderClient(93);
    }
}

// Destroys the shared client and clears its published slot.
extern "C" void ReleaseSharedRenderClient()
{
    if (lbl_8061FF74) {
        delete lbl_8061FF74;
        lbl_8061FF74 = 0;
    }
}

// Releases the shared client before the slot's owner is destroyed.
cSharedRenderClientHandle::~cSharedRenderClientHandle()
{
    Release();
}

// Keeps the shared client available to this owner.
void cSharedRenderClientHandle::Initialize()
{
    EnsureSharedRenderClient();
    mClient = lbl_8061FF74;
}

// Drops the shared client and clears the owner's reference.
void cSharedRenderClientHandle::Release()
{
    ReleaseSharedRenderClient();
    mClient = 0;
}

// Creates the shared pool with the capacities requested by the startup mode.
extern "C" void EnsureRenderClientPool(int alternate)
{
    if (!lbl_8061FF44) {
        if (alternate) {
            lbl_8061FF44 = new ((cMemHeap*)0x100) cRenderClientPool(270, 0, 4096, 300);
        } else {
            lbl_8061FF44 = new ((cMemHeap*)0x100) cRenderClientPool(130, 30, 2048, 165);
        }
    }
}

// Runs the concrete pool destructor and drops the shared reference.
extern "C" void ReleaseRenderClientPool()
{
    if (lbl_8061FF44) {
        delete lbl_8061FF44;
        lbl_8061FF44 = 0;
    }
}

// Starts with no active parts and grows the node pool five at a time.
cActorModel::cActorModel() : mNodes(0, 5)
{
}

// Places the part in the active list at the caller's priority.
void cActorModel::AddPart(cActorModelPart* part, int priority)
{
    fn_802A6458(&mNodes, part, priority);
}

// Returns the first active part with this id, or null when the id is absent.
cActorModelPart* cActorModel::FindPart(int id)
{
    for (cNodeListEntry* node = mNodes.GetHead(); node; node = node->mNext) {
        cActorModelPart* part = (cActorModelPart*)node->mClient;
        if (part->GetId() == id)
            return part;
    }
    return 0;
}

// Returns each node to the pool before destroying the part it held.
void cActorModel::Release()
{
    cNodeListEntry* node;
    while ((node = mNodes.GetHead()) != 0) {
        cActorModelPart* part = (cActorModelPart*)node->mClient;
        mNodes.Recycle(node);
        delete part;
    }
}
