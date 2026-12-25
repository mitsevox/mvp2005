// render_all.cpp: what draws the scenes, the ballpark's light, rain and fog, particles and movies, as EA
// built it, one object that includes its source files in turn; the functions not placed in a file of their
// own yet stand here. The names of the folder and of the file are ours: EA's are not in the binary
// (docs/filemap.md "The remaining game objects").
#include "common/assetmanager/assetmanager.h"
#include "eagl/Unk803D7868.h"
#include "eagl/rendercontext.h"
#include "gamelib/gamelib.h"
#include "native_render_model.h"
#include "native_render_resources.h"
#include "realcore/realmem.h"
#include "realgraph/realfont/font.h"
#include "common/render/native_render_api.h"
#include "common/render/scenerender.h"

#include "common/render/debugtext.cpp"
#include "common/render/actorrenderclient.cpp"
#include "common/render/crowdrender.cpp"
#include "common/render/loadingscreens.cpp"
#include "common/render/rendermanager.cpp"
#include "common/render/gputimer.cpp"
#include "common/render/renderstates.cpp"
#include "common/render/particles.cpp"
#include "common/render/rain.cpp"
#include "common/render/beastlight.cpp"
#include "common/render/stadiumrender.cpp"
#include "common/render/beastscalability.cpp"
#include "common/render/fog.cpp"
#include "common/render/sharedrenderclient.cpp"
#include "common/render/textureanim.cpp"
#include "common/render/geometryanim.cpp"
#include "common/render/screeneffects.cpp"
#include "common/render/movieplayer.cpp"
#include "common/render/viewport.cpp"
#include "common/render/presentationview.cpp"
#include "common/render/scenerenderer.cpp"
#include "common/render/nativegputimer.cpp"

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

// Releases a prior copy and starts a new session. Nothing makes the texture, so it returns 0, and
// the size that is asked for is not used.
extern "C" EAGL::TAR* PrepareBackBufferCopy(int, int, int)
{
    if (lbl_8061F970)
        BackBufferCopy::Release();
    BeginBackBufferCopy();
    return lbl_8061F970;
}

// Frees the copy's texture and its storage, and ends the session.
int BackBufferCopy::Release()
{
    if (lbl_8061F970) {
        delete lbl_8061F970;
        lbl_8061F970 = 0;
        MEM_free(lbl_8061F974);
        lbl_8061F974 = 0;
    }
    EndBackBufferCopy();
    return 1;
}

extern "C" void fn_80308E5C(RenderModelBinding* binding);

// Takes ownership of an archive after releasing the binding's existing resources.
extern "C" void ReplaceRenderBindingTexture(RenderModelBinding* binding, EAGL::TAR* texture)
{
    fn_80308E5C(binding);
    binding->mTexture = texture;
}

extern cRenderClientPool* lbl_8061FF44;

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

// Nothing is done around a shadow in this build.
void cRenderManager::BeginShadow()
{
}

void cRenderManager::EndShadow()
{
}

// Nor when the size of the picture is set.
void cRenderManager::Unk80312DA8()
{
}

void cRenderManager::Unk80312DAC(int)
{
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

// The debug menu's settings go before those of the scripts.
void cDepthOfField::Force(int on, const cDepthOfFieldParameters* parameters)
{
    if (on)
        mState.mForced = parameters;
    else
        mState.mForced = 0;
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
    mNodes.Insert(part, priority);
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

// Bends the skeleton for the first part and draws all of them.
void cActorModel::Update()
{
    bool isPosed = false;
    for (cNodeListEntry* node = mNodes.GetHead(); node; node = node->mNext) {
        cActorModelPart* part = (cActorModelPart*)node->mClient;
        if (!isPosed) {
            isPosed = true;
            part->UpdatePose();
        }
        if (part->GetId() == kPartHead)
            part->DrawHead(gHeadNode);
        else
            part->Draw();
    }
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

// Also turns the mirroring of left-handed players back on.
void cRenderManager::LoadReservedFont()
{
    lbl_8061E978->LoadFont(cAssetManager::kReservedFont);
    mUnk1F8 = 0;
    gMirroringOff = 0;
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

// For each slot the next one with the same name. All the models share this one table.
extern int gNextGroupSlot[RenderModelGroupSlots::kSlotCount];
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
            mSlots[i]->mIsVisible = 1;
    }
}

// Clears the group pointers and terminates the chains when linking is enabled.
void RenderModelGroupSlots::Reset()
{
    for (int i = 0; i < kSlotCount; ++i) {
        mSlots[i] = 0;
        if (mUsesChains)
            gNextGroupSlot[i] = kEndOfChain;
    }
    mCount = 0;
}

// EA's slip: the count goes up before it is tested and stays up. The last slot is never given to a group that
// is not in the list, and with too many groups EnableAll reads past the end of the table.
void RenderModelGroupSlots::Bind(EAGL::Model* model, const char* const* names, int count, int usesChains)
{
    mUsesChains = usesChains;
    Reset();
    int groupCount = model->GetGroupCount();
    mCount = count;
    for (int i = 0; i < groupCount; ++i) {
        // The part of the name before the tilde is what counts.
        char base[128];
        char name[128];
        int slot = kNoSlot;
        strcpy(name, model->GetGroupName(i));
        char* tilde = strchr(name, '~');
        if (!tilde) {
            strcpy(base, name);
        } else {
            int length = tilde - name;
            strncpy(base, name, length);
            base[length] = 0;
        }
        bool isFound = false;
        for (int j = 0; j < count; ++j) {
            if (strncmp(names[j], base, strlen(names[j])) == 0) {
                slot = j;
                isFound = true;
                break;
            }
        }
        if (!isFound) {
            slot = mCount++;
            if (mCount >= kSlotCount)
                slot = kNoSlot;
        }
        if (slot != kNoSlot) {
            if (mSlots[slot]) {
                int last = slot;
                if (mUsesChains) {
                    while (gNextGroupSlot[last] != kEndOfChain)
                        last = gNextGroupSlot[last];
                }
                slot = mCount++;
                if (mCount >= kSlotCount)
                    slot = kNoSlot;
                if (slot == kNoSlot)
                    continue;
                if (mUsesChains)
                    gNextGroupSlot[last] = slot;
            }
            mSlots[slot] = model->GetGroup(i);
            if (mUsesChains)
                gNextGroupSlot[slot] = kEndOfChain;
        }
    }
}

// Activates the selected slot and any slots sharing its name.
void RenderModelGroupSlots::Enable(int index)
{
    if (mUsesChains) {
        while (index != kEndOfChain) {
            if (mSlots[index])
                mSlots[index]->mIsVisible = 1;
            index = gNextGroupSlot[index];
        }
    } else if (mSlots[index]) {
        mSlots[index]->mIsVisible = 1;
    }
}

// Deactivates the selected slot and any slots sharing its name.
void RenderModelGroupSlots::Disable(int index)
{
    if (mUsesChains) {
        while (index != kEndOfChain) {
            if (mSlots[index])
                mSlots[index]->mIsVisible = 0;
            index = gNextGroupSlot[index];
        }
    } else if (mSlots[index]) {
        mSlots[index]->mIsVisible = 0;
    }
}

// Joins the actor's model.
cActorModelPart::cActorModelPart(cActorModel* model, int id)
{
    model->AddPart(this, 0);
    mId = id;
    mUnk00 = 0;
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
