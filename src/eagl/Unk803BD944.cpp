// The EAGLAnim pool and animation-directory routines in the existing retail text range.
#include "eagl/eaglanim.h"

#include <string.h>

extern "C" {
extern unsigned short lbl_80626DD4[26];
extern char* lbl_80626E08; // Pool base.
extern char* lbl_80626E0C; // Next unallocated byte.
extern unsigned int lbl_80626E10; // Reserved bytes.
extern unsigned short lbl_80626E14; // Cleared when the pool is initialized.
extern EAGLAnim::FreeBlock* lbl_80626E18[26]; // Type-specific free lists.
extern EAGLAnim::FreeBlock* lbl_80626E80[256]; // Size-bucket free lists.
}

namespace EAGLAnim {

// Releasing the manager itself leaves the shared pool to CleanupAux.
MemoryPoolManager::~MemoryPoolManager() {
}

// Bytes already carved out of the pool, including blocks on the free lists.
unsigned int MemoryPoolManager::GetUsedPoolSizeAux() {
    return lbl_80626E0C - lbl_80626E08;
}

// Reports capacity that has not yet been carved out of the pool.
unsigned int MemoryPoolManager::GetFreePoolSizeAux() {
    return lbl_80626E10 - lbl_80626DD0->GetUsedPoolSizeAux();
}

// Allocates a channel from the free list for its kind or carves a new slot.
void* MemoryPoolManager::NewBlockByIdxAux(unsigned short index) {
    FreeBlock* block = lbl_80626E18[index];
    if (block == 0) {
        ((FreeBlock*)lbl_80626E0C)->next = 0;
        lbl_80626E18[index] = (FreeBlock*)lbl_80626E0C;
        lbl_80626E0C += lbl_80626DD4[index];
        block = lbl_80626E18[index];
    }
    lbl_80626E18[index] = block->next;
    return block;
}

// Reuses a size-bucket block or reserves a new block with its bucket in the preceding word.
void* MemoryPoolManager::NewBlockAux(unsigned int size) {
    unsigned char index = size >> 4;
    FreeBlock* block = lbl_80626E80[index];
    if (block != 0) {
        lbl_80626E80[index] = block->next;
    } else {
        *(unsigned int*)lbl_80626E0C = index;
        block = (FreeBlock*)(lbl_80626E0C + sizeof(unsigned int));
        lbl_80626E0C += ((index + 1) << 4) + sizeof(unsigned int);
    }
    return block;
}

// Rewinds the allocation cursor and discards both sets of recycled blocks.
void MemoryPoolManager::ResetPoolAux() {
    lbl_80626E0C = lbl_80626E08;
    for (int i = 255; i >= 0; i--) {
        lbl_80626E80[i] = 0;
    }
    for (int i = 25; i >= 0; i--) {
        lbl_80626E18[i] = 0;
    }
}

// Reserves the shared animation pool and initializes its allocation state.
void MemoryPoolManager::InitAux(unsigned int size) {
    lbl_80626E10 = size;
    lbl_80626E08 = (char*)EAGLInternal::EAGLMalloc(size, "EAGLAnim Memory Pool");
    lbl_80626E14 = 0;
    lbl_80626DD0->ResetPoolAux();
}

// Returns the pool's original allocation to EAGL.
void MemoryPoolManager::CleanupAux() {
    EAGLInternal::EAGLFree(lbl_80626E08, lbl_80626E10);
}

// Recycles a channel into the free list for its allocation kind.
void MemoryPoolManager::FreeBlockByIdxAux(unsigned short index, void* block) {
    FreeBlock* freeBlock = (FreeBlock*)block;
    freeBlock->next = lbl_80626E18[index];
    lbl_80626E18[index] = freeBlock;
}

// The size bucket is stored immediately before the data returned to the caller.
void MemoryPoolManager::FreeBlockAux(void* block) {
    unsigned int index = ((unsigned int*)block)[-1];
    FreeBlock* freeBlock = (FreeBlock*)block;
    freeBlock->next = lbl_80626E80[index];
    lbl_80626E80[index] = freeBlock;
}

// The loaded map owns embedded players. Recycle separately allocated players by kind.
void MemoryPoolManager::DeleteFnAnimAux(FnAnim* animation) {
    AnimTypeId::Type kind = animation->mKind;
    if (kind == AnimTypeId::StatelessQuaternion) {
        return;
    }
    if (kind == AnimTypeId::StatelessThreeComponent) {
        return;
    }
    if (kind == AnimTypeId::PalettePose) {
        return;
    }
    animation->~FnAnim();
    lbl_80626DD0->FreeBlockByIdxAux(kind, animation);
}

// An animation mask starts uniformly enabled or disabled.
BoneMask::BoneMask(bool enabled) {
    SetAll(enabled);
}

// Selects or excludes the entire skeleton.
void BoneMask::SetAll(bool enabled) {
    if (enabled) {
        memset(mBits, 0xFF, sizeof(mBits));
    } else {
        memset(mBits, 0, sizeof(mBits));
    }
}

// Changes the selection for one bone without disturbing its neighbors.
void BoneMask::SetBone(int bone, bool enabled) {
    if (enabled) {
        mBits[bone >> 5] |= 1U << (bone & 31);
    } else {
        mBits[bone >> 5] &= ~(1U << (bone & 31));
    }
}

// Gives each map its channel-specific initialization during bank load.
void AnimBank::Constructor(void* data, EAGL::DynamicLoader*, const char*) {
    AnimBank* bank = (AnimBank*)data;
    for (int i = bank->mNumAnims - 1; i >= 0; --i) {
        lbl_80626DD0->InitAnimMemoryMapAux(bank->mAnims[i]);
    }
}

// Loaded banks need no separate destructor work.
void AnimBank::Destructor(void*) {
}

// Looks up an animation by name and returns -1 when the bank has no entry.
int AnimBank::GetAnimIndex(const char* name) {
    int low = 0;
    int high = mNumAnims - 1;
    while (low <= high) {
        int middle = (low + high) >> 1;
        int comparison = strcmp(name, mAnimNames[middle]);
        if (comparison > 0) {
            low = middle + 1;
        } else if (comparison < 0) {
            high = middle - 1;
        } else {
            return middle;
        }
    }
    return -1;
}

// Initializes the child maps before the compound channel can play.
void CompoundChannel::InitAnimMemoryMap(AnimMemoryMap*) {
    for (int i = mNumChildren - 1; i >= 0; --i) {
        lbl_80626DD0->InitAnimMemoryMapAux(mChildren[i]);
    }
}

// Finds the optional entry for this key in the sorted trailing table.
inline const AttributeBlock::Entry* AttributeBlock::FindAttribute(AttributeId id) const {
    int low = 0;
    int high = mNumEntries - 1;
    while (low <= high) {
        int middle = (low + high) >> 1;
        if (id.value > mEntries[middle].id.value) {
            low = middle + 1;
        } else if (id.value < mEntries[middle].id.value) {
            high = middle - 1;
        } else {
            return &mEntries[middle];
        }
    }
    return 0;
}

// Updates the caller's result only when the block contains the requested attribute.
bool AttributeBlock::GetAttribute(AttributeId id, void*& value) const {
    const Entry* entry = FindAttribute(id);
    if (entry != 0) {
        value = entry->value;
        return true;
    }
    return false;
}

// The base player has no animated bone selection to report.
bool FnAnim::GetAnimatedBones(BoneMask*, int&, int&, int&) {
    return false;
}

// The base player contributes no bones to a shared selection.
bool FnAnim::GetAnimatedBonesAux(BoneMask*, int&, int&, int&) {
    return false;
}

// Returns the first available phase track when scanning the child channels in reverse.
PhaseChannel* FnCompoundChannel::GetPhaseChan() {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        PhaseChannel* phase = mChildren[i]->GetPhaseChan();
        if (phase != 0) {
            return phase;
        }
    }
    return 0;
}

// Combines animated bone marks and bounds from the child channels.
bool FnCompoundChannel::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->GetAnimatedBonesAux(mask, count, first, last);
    }
    return found;
}

// Releases cached child players and their array when compound playback ends.
FnCompoundChannel::~FnCompoundChannel() {
    if (mChildren != 0) {
        for (int i = ((const CompoundChannel*)mMap)->mNumChildren - 1; i >= 0; --i) {
            lbl_80626DD0->DeleteFnAnimAux(mChildren[i]);
        }
        lbl_80626DD0->FreeBlockAux(mChildren);
    }
}

// Rebinds the compound map and releases cached child players before their next use.
void FnCompoundChannel::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    if (mChildren != 0) {
        for (int i = ((const CompoundChannel*)map)->mNumChildren - 1; i >= 0; --i) {
            lbl_80626DD0->DeleteFnAnimAux(mChildren[i]);
        }
        lbl_80626DD0->FreeBlockAux(mChildren);
    }
    mChildren = 0;
}

// Starts a fresh bone selection before collecting the child tracks.
bool FnCompoundChannel::GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last) {
    mask->SetAll(false);
    count = 0;
    return GetAnimatedBonesAux(mask, count, first, last);
}

// Adds the fast quaternion track’s animated bones to the shared selection.
bool FnDeltaQFast::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaQFast* channel = (const DeltaQFast*)mMap;
    for (int i = channel->mNumBones - 1; i >= 0; --i) {
        unsigned char bone = channel->mBones[i];
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Collects the bones animated by the three-component delta channels.
bool FnDeltaF3::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaF3* channel = (const DeltaF3*)mMap;
    for (int i = channel->mNumBoneOffsets - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / 12;
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Adds the quaternion delta track’s animated bones to the shared selection.
bool FnDeltaQ::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaQ* channel = (const DeltaQ*)mMap;
    for (int i = channel->mNumBones - 1; i >= 0; --i) {
        unsigned char bone = channel->mBones[i];
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Collects the bones animated by the single-component delta channels.
bool FnDeltaF1::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaF1* channel = (const DeltaF1*)mMap;
    for (int i = channel->mNumBoneOffsets - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / 12;
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Adds the single-quaternion track’s animated bones to the shared selection.
bool FnDeltaSingleQ::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaSingleQ* channel = (const DeltaSingleQ*)mMap;
    for (int i = channel->mNumBones - 1; i >= 0; --i) {
        unsigned char bone = channel->mBones[i];
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Collects the bones animated by the interpolated delta channels.
bool FnDeltaLerpChan::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaPlaybackMap* channel = (const DeltaPlaybackMap*)mMap;
    for (int i = channel->mData->mNumChannels - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / 12;
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Collects the bones animated by the four-component delta channels.
bool FnDeltaQuatChan::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaPlaybackMap* channel = (const DeltaPlaybackMap*)mMap;
    for (int i = channel->mData->mNumChannels / 4 - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / 12;
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Collects the bones animated by the interpolated key channels.
bool FnKeyLerpChan::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const KeyDeltaMap* channel = (const KeyDeltaMap*)mMap;
    for (int i = channel->mData->mNumChannels - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / 12;
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Collects the bones animated by the four-component keyed channels.
bool FnKeyQuatChan::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const KeyDeltaMap* channel = (const KeyDeltaMap*)mMap;
    for (int i = channel->mData->mNumChannels / 4 - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / 12;
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
        } else {
            if (bone < first) {
                first = bone;
            }
            if (bone > last) {
                last = bone;
            }
        }
        ++count;
        mask->SetBone(bone, true);
    }
    return true;
}

// Dispatches events from every child track over the playback interval.
bool FnCompoundChannel::EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        previousTime *= (int)mFramesPerSecond;
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalEvent(previousTime, time, handlers, data);
    }
    return found;
}

// Collects scale, rotation and translation samples from all compound channels.
bool FnCompoundChannel::EvalSQT(float time, float* pose, const BoneMask* mask) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalSQT(time, pose, mask);
    }
    return found;
}

// Collects palette-pose samples from all compound channels.
bool FnCompoundChannel::EvalPose(float time, const PosePaletteBank* palette, float* pose) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalPose(time, palette, pose);
    }
    return found;
}

// Accumulates the single-time sample results from every child.
bool FnCompoundChannel::EvalAtTime(float time, float* values) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalAtTime(time, values);
    }
    return found;
}

// Collects planar motion samples from the compound tracks.
bool FnCompoundChannel::EvalVel2D(float time, float* velocity) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalVel2D(time, velocity);
    }
    return found;
}

// Collects keyed state samples with the compound track’s playback timing.
bool FnCompoundChannel::EvalState(float time, State* state) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalState(time, state);
    }
    return found;
}

// Samples every child track over the compound playback interval.
void FnCompoundChannel::Eval(float previousTime, float time, float* values) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    if (mChildren == 0) {
        mChildren = (FnAnim**)lbl_80626DD0->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = lbl_80626DD0->NewFnAnimAux(channel->mChildren[i]);
        }
    }
    if (mUseFPS) {
        previousTime *= (int)mFramesPerSecond;
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        mChildren[i]->Eval(previousTime, time, values);
    }
}

// Returns the first matching child time in the caller’s playback units.
bool FnCompoundChannel::FindTime(const StateTest& test, float time, float& match) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        if (mChildren[i]->FindTime(test, time, match)) {
            if (mUseFPS) {
                match /= (int)mFramesPerSecond;
            }
            return true;
        }
    }
    return false;
}

// Combines phase samples from the compound children.
bool FnCompoundChannel::EvalPhase(float time, PhaseValue& phase) {
    const CompoundChannel* channel = (const CompoundChannel*)mMap;
    bool found = false;
    if (mUseFPS) {
        time *= (int)mFramesPerSecond;
    }
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        found |= mChildren[i]->EvalPhase(time, phase);
    }
    return found;
}

// A base channel has no sample components.
int FnAnim::GetDimension() const {
    return 0;
}

// Frame-rate changes are handled by channel types with their own timing.
void FnAnim::UseFPS(bool) {
}

// The base channel leaves the destination samples untouched.
void FnAnim::Eval(float, float, float*) {
}

// The base channel has no duration to report to the caller.
bool FnAnim::GetLength(float&) const {
    return false;
}

// Phase matching requires a channel that supplies phase data.
bool FnAnim::FindMatchTime(const MatchPhaseInput&, float&) const {
    return false;
}

// The base channel provides no scale, rotation or translation sample.
bool FnAnim::EvalSQT(float, float*, const BoneMask*) {
    return false;
}

// The base channel leaves the caller's phase value unchanged.
bool FnAnim::EvalPhase(float, PhaseValue&) {
    return false;
}

// Planar velocity is available only on channels that supply motion data.
bool FnAnim::EvalVel2D(float, float*) {
    return false;
}

// The base channel dispatches no animation events over the interval.
bool FnAnim::EvalEvent(float, float, EventHandler**, void*) {
    return false;
}

// The base channel leaves the single-time sample output untouched.
bool FnAnim::EvalAtTime(float, float*) {
    return false;
}

// The base channel supplies no keyed state sample.
bool FnAnim::EvalState(float, State*) {
    return false;
}

// The base channel leaves the palette pose output unchanged.
bool FnAnim::EvalPose(float, const PosePaletteBank*, float*) {
    return false;
}

// The base channel cannot supply a time for the requested state.
bool FnAnim::FindTime(const StateTest&, float, float&) {
    return false;
}

// A channel with no phase track has no phase map to expose.
PhaseChannel* FnAnim::GetPhaseChan() {
    return 0;
}

// The base channel provides no optional playback attributes.
const AttributeBlock* FnAnim::GetAttributeBlock() {
    return 0;
}

// A mapped player starts unbound with its playback word cleared.
FnAnimWithMap::FnAnimWithMap() {
    mUnk04 = 0;
    mMap = 0;
}

// Connects the player to the loaded animation data.
void FnAnimWithMap::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// Lets channel tools access the animation data attached to the player.
AnimMemoryMap* FnAnimWithMap::GetAnimMemoryMap() {
    return mMap;
}

// A read-only player exposes the same attached animation data.
const AnimMemoryMap* FnAnimWithMap::GetAnimMemoryMap() const {
    return mMap;
}

// Returns the number of components in a sample.
int FnAnimWithMap::GetDimension() const {
    return mMap->mDimension;
}

// Reports the length in source frames.
bool FnRawStateChan::GetLength(float& length) const {
    length = ((const RawStateChannel*)mMap)->mNumFrames;
    return true;
}

// Releases the player through the animation allocator when it owns its instance.
FnRawStateChan::~FnRawStateChan() {
}

// The state array reflects the end of the evaluation interval.
void FnRawStateChan::Eval(float, float time, float* values) {
    EvalState(time, (State*)values);
}

// Reports the component count shared by the child tracks.
int FnCompoundChannel::GetDimension() const {
    return mMap->mDimension;
}

// Converts the compound track's frame count to seconds when FPS mode is enabled.
bool FnCompoundChannel::GetLength(float& length) const {
    length = ((const CompoundChannel*)mMap)->mNumFrames;
    if (mUseFPS) {
        length /= (unsigned int)mFramesPerSecond;
    }
    return true;
}

// Returns the compound map's attribute block.
const AttributeBlock* FnCompoundChannel::GetAttributeBlock() {
    return ((const CompoundChannel*)mMap)->mAttributes;
}

// Reports the raw pose track's length in frames.
bool FnRawPoseChannel::GetLength(float& length) const {
    length = ((const RawPoseChannel*)mMap)->mNumFrames;
    return true;
}

// Samples the full pose at the interval's final time.
void FnRawPoseChannel::Eval(float, float time, float* values) {
    ((RawPoseChannel*)mMap)->Eval(time, values, mInterpolate, 0);
}

// Produces the SQT pose with the caller's bone selection.
bool FnRawPoseChannel::EvalSQT(float time, float* pose, const BoneMask* mask) {
    ((RawPoseChannel*)mMap)->Eval(time, pose, mInterpolate, mask);
    return true;
}

// Makes the loaded phase track available to callers that align playback.
PhaseChannel* FnPhaseChan::GetPhaseChan() {
    return (PhaseChannel*)mMap;
}

// Reports the phase track's length in frames independently of its lane count.
bool FnPhaseChan::GetLength(float& length) const {
    length = ((const PhaseChannel*)mMap)->mNumFrames;
    return true;
}

// Restarts phase tracking and reads the lane count encoded in the map flags.
void FnPhaseChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    const PhaseChannel* channel = (const PhaseChannel*)map;
    mUnk10 = 0;
    mNumKeys = channel->mNumKeys;
    bool lowFlag = channel->mFlags & 1;
    mFlag14 = !lowFlag;
    unsigned char lanes;
    if (channel->mFlags & 8) {
        lanes = 1;
    } else if (channel->mFlags & 16) {
        lanes = 2;
    } else if (channel->mFlags & 32) {
        lanes = 4;
    } else {
        lanes = (channel->mFlags & 64) ? 8 : 1;
    }
    mNumLanes = lanes;
}

// Reports the quaternion track's sample width.
int FnStatelessQ::GetDimension() const {
    return mMap->mDimension;
}

// Attaches the loaded quaternion track.
void FnStatelessQ::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// Uses the last sparse frame if present, otherwise each frame has one sample.
bool FnStatelessQ::GetLength(float& length) const {
    const StatelessQ* channel = (const StatelessQ*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

// Samples the final quaternion pose with all bones enabled.
void FnStatelessQ::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Supplies optional track metadata such as frame-rate information.
const AttributeBlock* FnStatelessQ::GetAttributeBlock() {
    return ((const StatelessQ*)mMap)->mAttributes;
}

// Reports the three-component track's sample width.
int FnStatelessF3::GetDimension() const {
    return mMap->mDimension;
}

// Attaches the loaded three-component track.
void FnStatelessF3::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// The length includes the final frame in a sparse track.
bool FnStatelessF3::GetLength(float& length) const {
    const StatelessF3* channel = (const StatelessF3*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = (unsigned short)frames;
    return true;
}

// Samples the final three-component pose with all bones enabled.
void FnStatelessF3::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Supplies optional track metadata such as frame-rate information.
const AttributeBlock* FnStatelessF3::GetAttributeBlock() {
    return ((const StatelessF3*)mMap)->mAttributes;
}

// Reports the palette animation's sample width.
int FnPoseAnim::GetDimension() const {
    return mMap->mDimension;
}

// Starts palette sampling from the first key in the new map.
void FnPoseAnim::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    mKeyIndex = 0;
}

// Samples the entire quaternion delta pose at the end of the interval.
void FnDeltaQFast::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Binds the new map and invalidates both cached samples.
void FnDeltaF3::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    mNextCachedFrame = mCachedFrame = -1;
}

// Samples the three-component delta pose at the interval endpoint.
void FnDeltaF3::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Passes the same time to both ends of the three-component sample interval.
bool FnDeltaF3::EvalAtTime(float time, float* values) {
    Eval(time, time, values);
    return true;
}

// Supplies planar velocity by sampling the delta track at one time.
bool FnDeltaF3::EvalVel2D(float time, float* velocity) {
    Eval(time, time, velocity);
    return true;
}

// Attaches the map used by the quaternion delta sampler.
void FnDeltaQ::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// Binds the new map and invalidates both cached samples.
void FnDeltaF1::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    mNextCachedFrame = mCachedFrame = -1;
}

// Samples the single-component delta track at the interval endpoint.
void FnDeltaF1::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Passes the same time to both ends of the single-component sample interval.
bool FnDeltaF1::EvalAtTime(float time, float* values) {
    Eval(time, time, values);
    return true;
}

// The single-component velocity track is sampled at one time.
bool FnDeltaF1::EvalVel2D(float time, float* velocity) {
    Eval(time, time, velocity);
    return true;
}

// Attaches the map used by the single-quaternion delta sampler.
void FnDeltaSingleQ::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// Samples the interpolated keyed pose at the interval endpoint.
void FnKeyLerpChan::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Samples the keyed quaternion pose at the interval endpoint.
void FnKeyQuatChan::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Samples the interpolated delta track over a zero-length interval.
bool FnDeltaLerpChan::EvalAtTime(float time, float* values) {
    Eval(time, time, values);
    return true;
}

// Supplies planar velocity from a single point on the interpolated track.
bool FnDeltaLerpChan::EvalVel2D(float time, float* velocity) {
    Eval(time, time, velocity);
    return true;
}

// Samples the complete blended run pose at the interval endpoint.
void FnRunBlender::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Samples the complete blended turn pose at the interval endpoint.
void FnTurnBlender::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Dispatches the interval to the active event tracks in their local time.
void FnEventBlender::Eval(float previousTime, float time, float* values) {
    if (time <= mTransitionBegin) {
        mFirst->Eval(previousTime - mFirstStart, time - mFirstStart, values);
    } else if (time >= mTransitionEnd) {
        mSecond->Eval(previousTime - mSecondStart, time - mSecondStart, values);
    } else {
        switch (mMode) {
        case 0:
            mFirst->Eval(previousTime - mFirstStart, time - mFirstStart, values);
            break;
        case 1:
            mSecond->Eval(previousTime - mSecondStart, time - mSecondStart, values);
            break;
        default:
            mFirst->Eval(previousTime - mFirstStart, time - mFirstStart, values);
            mSecond->Eval(previousTime - mSecondStart, time - mSecondStart, values);
            break;
        }
    }
}

// Releases event blender memory through the current EAGL allocator.
void FnEventBlender::operator delete(void* pointer, unsigned int size) {
    EAGLInternal::EAGLFree(pointer, size);
}

// Releases raw pose player memory through the current EAGL allocator.
void FnRawPoseChannel::operator delete(void* pointer, unsigned int size) {
    EAGLInternal::EAGLFree(pointer, size);
}

// Counts root-motion cycles outside the active range of the run blend.
int FnRunBlender::CountCycles(float time, float start, float end) const {
    float duration = end - start;
    if (time < start) {
        time = start - time;
        return (int)(time / duration);
    }
    if (time >= end) {
        time -= end;
        return (int)(time / duration) + 1;
    }
    return 0;
}

// Run blends leave the caller's phase value unchanged.
bool FnRunBlender::EvalPhase(float, PhaseValue&) {
    return false;
}

// Exposes the blended cycle duration for normalizing turn inputs.
float FnRunBlender::GetCycleDuration() const {
    return mCycleDuration;
}

// Samples the root rotation at the start of the run blend.
void FnRunBlender::ComputeStartRootQ(COORD4& root) const {
    ComputeRootQ(0.0f, 0.0f, root);
}

// Samples the root rotation at the final frame of each selected track.
void FnRunBlender::ComputeEndRootQ(COORD4& root) const {
    const PhaseChannel* first = mPhaseTracks[mTrackIndex];
    const PhaseChannel* second = mPhaseTracks[mTrackIndex + 1];
    ComputeRootQ(first->mNumFrames - 1, second->mNumFrames - 1, root);
}

// Turn blends leave the caller's phase value unchanged.
bool FnTurnBlender::EvalPhase(float, PhaseValue&) {
    return false;
}

// Counts root-motion cycles outside the active range of the turn blend.
int FnTurnBlender::CountCycles(float time, float start, float end) const {
    float duration = end - start;
    if (time < start) {
        time = start - time;
        return (int)(time / duration);
    }
    if (time >= end) {
        time -= end;
        return (int)(time / duration) + 1;
    }
    return 0;
}

// Starts a quaternion track's bone scan with an empty selection.
bool FnStatelessQ::GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last) {
    mask->SetAll(false);
    count = 0;
    return GetAnimatedBonesAux(mask, count, first, last);
}

// Adds quaternion tracks' bones to the selection, then includes its position track.
bool FnStatelessQ::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const StatelessQ* channel = (const StatelessQ*)mMap;
    for (int i = channel->mNumBones - 1; i >= 0; --i) {
        int bone = channel->mBoneIndices[i];
        if (!mask->IsBoneSet(bone)) {
            if (count == 0) {
                first = bone;
                last = bone;
            } else {
                if (bone < first) {
                    first = bone;
                }
                if (bone > last) {
                    last = bone;
                }
            }
            ++count;
            mask->SetBone(bone, true);
        }
    }
    if (channel->mPositionTrack != 0) {
        return channel->mPositionTrack->GetAnimatedBonesAux(mask, count, first, last);
    }
    return true;
}

// Starts a three-component track's bone scan with an empty selection.
bool FnStatelessF3::GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last) {
    mask->SetAll(false);
    count = 0;
    return GetAnimatedBonesAux(mask, count, first, last);
}

// Counts and marks the bones selected by the position track's component offsets.
bool FnStatelessF3::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const StatelessF3* channel = (const StatelessF3*)mMap;
    for (int i = channel->mNumComponents - 1; i >= 0; --i) {
        int bone = channel->mComponentOffsets[i] / sizeof(COORD3);
        if (!mask->IsBoneSet(bone)) {
            if (count == 0) {
                first = bone;
                last = bone;
            } else {
                if (bone < first) {
                    first = bone;
                }
                if (bone > last) {
                    last = bone;
                }
            }
            ++count;
            mask->SetBone(bone, true);
        }
    }
    return true;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaQ::GetLength(float& length) const {
    const DeltaQ* channel = (const DeltaQ*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaSingleQ::GetLength(float& length) const {
    const DeltaSingleQ* channel = (const DeltaSingleQ*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaF3::GetLength(float& length) const {
    const DeltaF3* channel = (const DeltaF3*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = (unsigned short)frames;
    return true;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaF1::GetLength(float& length) const {
    const DeltaF1* channel = (const DeltaF1*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = (unsigned short)frames;
    return true;
}

// Binds a delta track and prepares storage for its decoded channels.
void FnDeltaChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    const DeltaPlaybackMap* delta = (const DeltaPlaybackMap*)map;
    if (mSampleBuffer != 0) {
        int requested = delta->mData->mNumChannels;
        int previous = ((const DeltaPlaybackMap*)mMap)->mData->mNumChannels;
        if (requested >= previous) {
            lbl_80626DD0->FreeBlockAux(mSampleBuffer);
            mSampleBuffer = lbl_80626DD0->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
        }
    } else {
        mSampleBuffer = lbl_80626DD0->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
    }
    mMap = map;
    mCachedFrame = -1;
}

// Reports the loaded delta track duration in frames.
bool FnDeltaChan::GetLength(float& length) const {
    length = ((const DeltaPlaybackMap*)mMap)->mNumFrames;
    return true;
}

// Samples the full delta pose at the end of the interval.
void FnDeltaQ::Eval(float, float time, float* values) {
    EvalSQTMasked(time, 0, values);
}

// Samples the full delta pose at the end of the interval.
void FnDeltaSingleQ::Eval(float, float time, float* values) {
    EvalSQTMasked(time, 0, values);
}

// Ends raw pose playback; deleting the player releases its own storage.
FnRawPoseChannel::~FnRawPoseChannel() {
}

// Starts quaternion sampling at the first key of an unbound track.
FnStatelessQ::FnStatelessQ() {
    mKind = AnimTypeId::StatelessQuaternion;
    mKeyIndex = 0;
}

// Ends quaternion playback; deleting the player releases its own storage.
FnStatelessQ::~FnStatelessQ() {
}

// Identifies an unbound three-component player for the animation pool.
FnStatelessF3::FnStatelessF3() {
    mKind = AnimTypeId::StatelessThreeComponent;
}

// Ends position playback; deleting the player releases its own storage.
FnStatelessF3::~FnStatelessF3() {
}

// Starts palette pose sampling with the first key selected.
FnPoseAnim::FnPoseAnim() {
    mKind = AnimTypeId::PalettePose;
    mKeyIndex = 0;
}

// Ends playback through the inherited lifetime base.
inline FnAnim::~FnAnim() {
}

// The mapped player borrows its animation map.
FnAnimWithMap::~FnAnimWithMap() {
}

// Destroys the blender and lets its sized delete return its storage.
FnEventBlender::~FnEventBlender() {
}

// Reserve both sample buffers and expand the packed channel parameters.
void FnDeltaF3::InitBuffersAsRequired() {
    const DeltaF3* channel = (const DeltaF3*)mMap;
    if (channel->mNumBoneOffsets == 0) {
        return;
    }
    mSampleBuffer = mCurrentSamples = lbl_80626DD0->NewBlockAux(channel->mNumBoneOffsets * sizeof(float[4]));
    mNextSampleBuffer = mNextSamples = lbl_80626DD0->NewBlockAux(channel->mNumBoneOffsets * sizeof(float[4]));
    mDecodeTable = (DecodeParameters*)lbl_80626DD0->NewBlockAux(channel->mNumBoneOffsets * sizeof(DecodeParameters));
    const DeltaF3::ChannelParameters* input = channel->mChannelParameters;
    for (int i = 0; i < channel->mNumBoneOffsets; ++input, ++i) {
        for (int component = 0; component < 3; ++component) {
            mDecodeTable[i].mBase[component] = input->mBase[component];
            mDecodeTable[i].mAbsoluteStep[component] = input->mRange[component];
            mDecodeTable[i].mAbsoluteStep[component] *= 1.0f / 65535.0f;
            float bias = (int)input->mBias[component] * (1.0f / 65535.0f);
            mDecodeTable[i].mBias[component] = (bias + bias) * input->mRange[component] - input->mRange[component];
            float delta = (int)input->mDelta[component] * (1.0f / 65535.0f);
            mDecodeTable[i].mDeltaStep[component] = (delta + delta) * input->mRange[component];
            mDecodeTable[i].mDeltaStep[component] *= 1.0f / 255.0f;
        }
    }
}

// Starts an unbound delta player with no cached samples.
FnDeltaF3::FnDeltaF3()
    : mCachedFrame(-1), mSampleBuffer(0), mCurrentSamples(0), mNextCachedFrame(-1),
      mNextSampleBuffer(0), mNextSamples(0) {
    mKind = AnimTypeId::DeltaThreeComponent;
}

// Releases the three allocations made for delta sample decoding.
FnDeltaF3::~FnDeltaF3() {
    if (mCurrentSamples != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
        lbl_80626DD0->FreeBlockAux(mNextSampleBuffer);
        lbl_80626DD0->FreeBlockAux(mDecodeTable);
    }
}

// Reserve both sample buffers and expand the packed channel parameters.
void FnDeltaF1::InitBuffersAsRequired() {
    const DeltaF1* channel = (const DeltaF1*)mMap;
    if (channel->mNumBoneOffsets == 0) {
        return;
    }
    mSampleBuffer = mCurrentSamples = lbl_80626DD0->NewBlockAux(channel->mNumBoneOffsets * sizeof(float));
    mNextSampleBuffer = mNextSamples = lbl_80626DD0->NewBlockAux(channel->mNumBoneOffsets * sizeof(float));
    mDecodeTable = (DecodeParameters*)lbl_80626DD0->NewBlockAux(channel->mNumBoneOffsets * sizeof(DecodeParameters));
    const DeltaF1::ChannelParameters* input = channel->mChannelParameters;
    for (int i = 0; i < channel->mNumBoneOffsets; ++i, ++input) {
        mDecodeTable[i].mBase = input->mBase;
        mDecodeTable[i].mAbsoluteStep = input->mRange;
        mDecodeTable[i].mAbsoluteStep *= 1.0f / 65535.0f;
        float bias = (int)input->mBias * (1.0f / 65535.0f);
        mDecodeTable[i].mBias = (bias + bias) * input->mRange - input->mRange;
        float delta = (int)input->mDelta * (1.0f / 65535.0f);
        mDecodeTable[i].mDeltaStep = (delta + delta) * input->mRange;
        mDecodeTable[i].mDeltaStep *= 1.0f / 255.0f;
    }
}

// Starts an unbound delta player with no cached samples.
FnDeltaF1::FnDeltaF1()
    : mCachedFrame(-1), mSampleBuffer(0), mCurrentSamples(0), mNextCachedFrame(-1),
      mNextSampleBuffer(0), mNextSamples(0) {
    mKind = AnimTypeId::DeltaSingleComponent;
}

// Releases the three allocations made for delta sample decoding.
FnDeltaF1::~FnDeltaF1() {
    if (mCurrentSamples != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
        lbl_80626DD0->FreeBlockAux(mNextSampleBuffer);
        lbl_80626DD0->FreeBlockAux(mDecodeTable);
    }
}

// Starts the delta player with an empty sample cache.
FnDeltaQ::FnDeltaQ()
    : mKeyData(0), mDeltaData(0), mDeltaStride(-1), mCachedFrame(-1),
      mSampleBuffer(0), mSamples(0), mAuxiliaryData(0), mDecodeData(0) {
    mKind = AnimTypeId::DeltaQuaternion;
}

// Gives the player's owned decode storage back to the pool.
FnDeltaQ::~FnDeltaQ() {
    if (mSampleBuffer != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
    }
}

// Starts the delta player with an empty sample cache.
FnDeltaSingleQ::FnDeltaSingleQ()
    : mKeyData(0), mDeltaData(0), mDeltaStride(-1), mCachedFrame(-1),
      mSampleBuffer(0), mSamples(0), mAuxiliaryData(0), mDecodeData(0) {
    mKind = AnimTypeId::DeltaSingleQuaternion;
}

// Gives the player's owned decode storage back to the pool.
FnDeltaSingleQ::~FnDeltaSingleQ() {
    if (mSampleBuffer != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
        lbl_80626DD0->FreeBlockAux(mAuxiliaryData);
        lbl_80626DD0->FreeBlockAux(mDecodeData);
    }
}

// Starts the delta player with an empty sample cache.
FnDeltaChan::FnDeltaChan()
    : mCachedFrame(-1), mSampleBuffer(0), mIndexedBoneCount(0), mIndexedBones(0), mCachedMask(0) {
}

// Gives the player's owned decode storage back to the pool.
FnDeltaChan::~FnDeltaChan() {
    if (mSampleBuffer != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
    }
    if (mIndexedBones != 0) {
        lbl_80626DD0->FreeBlockAux(mIndexedBones);
    }
}

// Starts fast quaternion playback with no bound map or decoded samples.
FnDeltaQFast::FnDeltaQFast()
    : mSampleBuffer(0), mDeltaData(0), mDeltaStride(-1), mCachedCurrentFrame(-1),
      mCurrentSamples(0), mCurrentSampleBuffer(0), mCachedNextFrame(-1),
      mNextSamples(0), mNextSampleBuffer(0), mUnk34(0), mUnk38(0), mCachedMask(0) {
    mKind = AnimTypeId::DeltaFastQuaternion;
}

// Returns the allocation that backs the fast player's sample buffers.
FnDeltaQFast::~FnDeltaQFast() {
    if (mSampleBuffer != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
    }
}

// Releases the separately allocated keyed samples and selected bone indices.
FnKeyDeltaChan::~FnKeyDeltaChan() {
    if (mSampleBuffer != 0) {
        lbl_80626DD0->FreeBlockAux(mSampleBuffer);
    }
    if (mIndexedBones != 0) {
        lbl_80626DD0->FreeBlockAux(mIndexedBones);
    }
}

// Binds a keyed map and retains the decode buffer when it has spare capacity.
void FnKeyDeltaChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    const KeyDeltaMap* delta = (const KeyDeltaMap*)map;
    if (mSampleBuffer != 0) {
        int requested = delta->mData->mNumChannels;
        int previous = ((const KeyDeltaMap*)mMap)->mData->mNumChannels;
        if (requested >= previous) {
            lbl_80626DD0->FreeBlockAux(mSampleBuffer);
            mSampleBuffer = lbl_80626DD0->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
        }
    } else {
        mSampleBuffer = lbl_80626DD0->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
    }
    mMap = map;
    mCachedFrame = -1;
}

// The keyed channel includes the last indexed frame in its duration.
bool FnKeyDeltaChan::GetLength(float& length) const {
    const KeyDeltaMap* channel = (const KeyDeltaMap*)mMap;
    int frames = channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

} // namespace EAGLAnim
