#include "common/assetmanager/assetmanager.h"
#include "eagl/Unk803D7868.h"
#include "eagl/rendercontext.h"
#include "gamelib/gamelib.h"
#include "native_render_model.h"
#include "native_render_resources.h"
#include "realcore/realmem.h"
#include "realgraph/realfont/font.h"
#include "unk/native_render_api.h"

#include "unk/debugtext.cpp"
#include "unk/loadingscreens.cpp"
#include "unk/rendermanager.cpp"
#include "unk/renderstates.cpp"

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

// Restores clearing the embedded framebuffer on subsequent presentation.
void cRenderManager::RestoreScreenClear()
{
    EAGL::RenderContextExtension::SetScreenClearOptimization(true);
}

extern int lbl_8061F96C;
extern EAGL::TAR* lbl_8061F970;
extern void* lbl_8061F974;
extern "C" int fn_80306438();

// Starts a copy session, resetting the backing pointer only when inactive.
extern "C" void BeginBackBufferCopy()
{
    if (!lbl_8061F96C)
        lbl_8061F974 = 0;
    lbl_8061F96C = 1;
}

// Clears the session marker after the copy's storage has been released.
extern "C" void EndBackBufferCopy()
{
    lbl_8061F96C = 0;
}

// Releases a prior copy before starting a new session and returning the archive slot.
extern "C" EAGL::TAR* PrepareBackBufferCopy(int, int, int)
{
    if (lbl_8061F970)
        fn_80306438();
    BeginBackBufferCopy();
    return lbl_8061F970;
}

extern "C" void fn_80308414(RenderModelSlot* slot, const MATRIX4& matrix, const COORD4& colour,
                             int uvIndex, float offset);
extern "C" int fn_80308678(RenderModelSlot* slot, int count, EAGL::Model* model,
                            EAGL::TAR* texture, const COORD3& first, const COORD3& second);
extern "C" void fn_80308B5C(RenderModelCollection* collection);
extern "C" void fn_80308E5C(RenderModelBinding* binding);

// Tests the supplied point against the lower X and Z limits through the origin.
extern "C" bool IsAtOrAboveRenderOriginXZ(RenderModelSlot*, const COORD3& point)
{
    return !(point.x < 0.0f) && point.z >= 0.0f;
}

// Tests the supplied point against the upper X and Z limits through the origin.
extern "C" bool IsAtOrBelowRenderOriginXZ(RenderModelSlot*, const COORD3& point)
{
    return !(point.x > 0.0f) && point.z <= 0.0f;
}

// Releases the model instance and its bound arrays so the slot can be reused.
extern "C" int ReleaseRenderModelSlot(RenderModelSlot* slot)
{
    if (slot->mInstance) {
        delete slot->mInstance;
        slot->mInstance = 0;
    }
    if (slot->mStates) {
        delete[] slot->mStates;
        slot->mStates = 0;
    }
    if (slot->mMatrices) {
        delete[] slot->mMatrices;
        slot->mMatrices = 0;
    }
    if (slot->mUVOffsets) {
        delete[] slot->mUVOffsets;
        slot->mUVOffsets = 0;
    }
    if (slot->mColours) {
        delete[] slot->mColours;
        slot->mColours = 0;
    }
    slot->mCapacity = 0;
    slot->mCount = 0;
    return 1;
}

// Prepares a slot with the collection's existing model and texture archive.
extern "C" int PrepareRenderModelSlot(RenderModelCollection* collection, int slotIndex, int count,
                                      const COORD3& first, const COORD3& second)
{
    fn_80308678(&collection->mSlots[slotIndex], count, collection->mModel, collection->mTexture,
                first, second);
    return 1;
}

// Allocates the slot array once. A collection with slots keeps its current allocation.
extern "C" int AllocateRenderModelSlots(RenderModelCollection* collection, int count)
{
    if (collection->mSlots)
        return 0;
    collection->mSlotCount = count;
    collection->mSlots = new ((cMemHeap*)0) RenderModelSlot[count];
    for (int i = 0; i < count; ++i) {
        collection->mSlots[i].mUnk1C = 0;
        collection->mSlots[i].mUnk20 = 0;
    }
    return 1;
}

// Reserves a list for the parsed indices before any entries are appended.
extern "C" int AllocateRenderIndexList(RenderModelCollection* collection, int listIndex, int capacity)
{
    collection->mIndexLists[listIndex].mCapacity = capacity;
    collection->mIndexLists[listIndex].mCount = 0;
    collection->mIndexLists[listIndex].mIndices = new ((cMemHeap*)0) int[capacity];
    return 1;
}

// Sends one parsed instance record to its collection's selected slot.
extern "C" void AppendRenderModelInstance(RenderModelCollection* collection, const MATRIX4& matrix,
                                           const COORD4& colour, int uvIndex, int slotIndex, float offset)
{
    fn_80308414(&collection->mSlots[slotIndex], matrix, colour, uvIndex, offset);
}

// Appends a parsed index to its reserved list in input order.
extern "C" void AppendRenderIndex(RenderModelCollection* collection, int entry, int listIndex)
{
    collection->mIndexLists[listIndex].mIndices[collection->mIndexLists[listIndex].mCount++] = entry;
}

// Takes ownership of an archive after releasing the collection's existing resources.
extern "C" void ReplaceRenderCollectionTexture(RenderModelCollection* collection, EAGL::TAR* texture)
{
    fn_80308B5C(collection);
    collection->mTexture = texture;
}

// Stores a component flag in the collection slot selected by the caller.
extern "C" void SetRenderCollectionComponentFlag(cStadiumComponentFlags* destination, int slot,
                                                  int flag)
{
    destination->mCollection->mComponentFlags[slot] = flag;
}

// Takes ownership of an archive after releasing the binding's existing resources.
extern "C" void ReplaceRenderBindingTexture(RenderModelBinding* binding, EAGL::TAR* texture)
{
    fn_80308E5C(binding);
    binding->mTexture = texture;
}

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

// Starts with the effect off.
cDepthOfField::cDepthOfField()
{
    mClient = 0;
    SetFrom(0);
}

// Releases the shared client before the slot's owner is destroyed.
cDepthOfField::~cDepthOfField()
{
    Release();
}

// Keeps the shared client available to this owner.
void cDepthOfField::Initialize()
{
    EnsureSharedRenderClient();
    mClient = lbl_8061FF74;
}

// Drops the shared client and clears the owner's reference.
void cDepthOfField::Release()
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

// Releases the resources attached to this target when its owning array is destroyed.
RenderTargetBuffers::~RenderTargetBuffers()
{
    Release();
}

// Reuses the target's capture texture for each framebuffer copy.
void RenderTargetBuffers::CaptureFramebuffer()
{
    CopyFramebuffer(mpCaptureTexture);
}

// Releases the first framebuffer target during graphics teardown.
void cRenderManager::ReleaseTextureTarget()
{
    mpTargets->mTextureTargets[0].Release();
}

// The default view owns the viewport used when no separate view is selected.
cPresentationView* cRenderManager::GetDefaultView()
{
    return mpTargets->mpDefaultView;
}

// Expresses the glyph rectangle's height as a fraction of the current render height.
float cRenderManager::MeasureTextHeightFraction(const unsigned char* text) const
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    FONT_getrect8(lbl_8061E978->GetReservedFont(), text, &x, &y, &width, &height);
    return height / mRenderHeight;
}

// Expresses the glyph rectangle's width as a fraction of the current render width.
float cRenderManager::MeasureTextWidthFraction(const unsigned char* text) const
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    FONT_getrect8(lbl_8061E978->GetReservedFont(), text, &x, &y, &width, &height);
    return width / mRenderWidth;
}

// Supplies a new emitter record to the tuning registry.
cTunables* cParticleEmitter::Create()
{
    return new (gMainHeap) cParticleEmitter;
}

// Resolves an emitter record by the hash of its name.
cParticleEmitter* cParticleEmitter::Find(unsigned int nameHash)
{
    return (cParticleEmitter*)cTunablesList::Get()->Find(0xD99143B6, nameHash, 0);
}

// Supplies a new system record to the tuning registry.
cTunables* cFxSystem::Create()
{
    return new (gMainHeap) cFxSystem;
}

// Resolves a system record by the hash of its name.
cFxSystem* cFxSystem::Find(unsigned int nameHash)
{
    return (cFxSystem*)cTunablesList::Get()->Find(0x77F3B9AB, nameHash, 0);
}

// Supplies a new light record to the tuning registry.
cTunables* cBeastLight::Create()
{
    return new (gMainHeap) cBeastLight;
}

// Supplies a new scalability record to the tuning registry.
cTunables* cBeastScalability::Create()
{
    return new (gMainHeap) cBeastScalability;
}

// Looks up the scalability record under the supplied name.
cBeastScalability* cBeastScalability::Find(const char* name)
{
    return (cBeastScalability*)cTunablesList::Get()->Find(0xCED26CE8, name);
}

// Looks up the viewport record under the supplied name.
cViewport* cViewport::Find(const char* name)
{
    return (cViewport*)cTunablesList::Get()->Find(0xE33E6A08, name);
}

// Uses a name hash when the caller already has one.
cViewport* cViewport::Find(unsigned int nameHash)
{
    return (cViewport*)cTunablesList::Get()->Find(0xE33E6A08, nameHash, 0);
}

// Supplies a new viewport record to the tuning registry.
cTunables* cViewport::Create()
{
    return new (gMainHeap) cViewport;
}

extern int lbl_806E0FA4[80];
extern int lbl_8061FF50;

// Starts with an empty table and no shared-name chains.
RenderModelGroupSlots::RenderModelGroupSlots()
{
    mCount = 0;
    mUsesChains = 0;
    Reset();
}

// Enables every group assigned to a slot.
void RenderModelGroupSlots::EnableAll()
{
    for (int i = 0; i < mCount; ++i) {
        if (mSlots[i])
            mSlots[i]->mEnabled = 1;
    }
}

// Clears the group pointers and terminates the chains when linking is enabled.
void RenderModelGroupSlots::Reset()
{
    for (int i = 0; i < 80; ++i) {
        mSlots[i] = 0;
        if (mUsesChains)
            lbl_806E0FA4[i] = 81;
    }
    mCount = 0;
}

// Activates the selected slot and any slots sharing its name.
void RenderModelGroupSlots::Enable(int index)
{
    if (mUsesChains) {
        while (index != 81) {
            if (mSlots[index])
                mSlots[index]->mEnabled = 1;
            index = lbl_806E0FA4[index];
        }
    } else if (mSlots[index]) {
        mSlots[index]->mEnabled = 1;
    }
}

// Deactivates the selected slot and any slots sharing its name.
void RenderModelGroupSlots::Disable(int index)
{
    if (mUsesChains) {
        while (index != 81) {
            if (mSlots[index])
                mSlots[index]->mEnabled = 0;
            index = lbl_806E0FA4[index];
        }
    } else if (mSlots[index]) {
        mSlots[index]->mEnabled = 0;
    }
}

// Restarts the submission sequence and clears the appropriate queues for this reset.
void cRenderClientPool::ResetQueues()
{
    if (mKeepPrimary)
        ClearAlternateQueue();
    else
        ClearPrimaryQueues();
    lbl_8061FF50 = 0;
    mKeepPrimary = 0;
}

// Discards all pending render submissions.
void cRenderClientPool::ClearQueues()
{
    ClearPrimaryQueues();
    ClearAlternateQueue();
}

// Clears the primary draw and text queues and rewinds each text buffer.
void cRenderClientPool::ClearPrimaryQueues()
{
    for (int i = 0; i < 6; ++i)
        mTextLengths[i] = 0;
    mPrimaryCount = 0;
    mTextCount = 0;
}

// A subsequent reset preserves the primary queues while this flag is set.
void cRenderClientPool::SetKeepPrimary(int keep)
{
    mKeepPrimary = keep;
}

// Discards submissions from the alternate draw queue.
void cRenderClientPool::ClearAlternateQueue()
{
    mAlternateCount = 0;
}
