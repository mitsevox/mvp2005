// EAGL's animation library: the memory its objects come from, banks of animations, and the classes that
// read a pose out of each kind of animation.
#include "eagl/eaglanim.h"
#include "eagl/quatblend.h"
#include "eagl/scratchbuffer.h"
#include "eagl/skeleton.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

extern "C" {
// The memory pool: how large a block of each type is, the pool's memory and the freed blocks.
unsigned short gTypeSizes[26] = {
    20, 24, 20, 28, 44, 20, 160, 32, 128, 92, 36, 36, 36,
    36, 28, 28, 20, 48, 64, 48, 48, 48, 24, 24, 24, 0,
};
char* gPoolStart = 0;
char* gPoolNext = 0; // The first byte that was never given out.
unsigned int gPoolSize = 0;
unsigned short gUnk80626E14 = 0; // Cleared when the pool is made.
void* gFreeByType[26] = {0}; // A freed block holds the next one in its first word.
void* gFreeBySize[256] = {0}; // By steps of 16 bytes.

int gStepsBack = 1; // Whether playing backwards takes steps back, not a bin from its start.
char* gUnk80627284 = 0; // A byte that the library allocates when it starts and never uses.
}

namespace EAGLAnim {

// Gives the player that lies right before a loaded map its dispatch table.
template <class Player>
static inline Player* PlacePlayer(AnimMemoryMap* map) {
    Player* place = (Player*)((char*)map - sizeof(Player));
    Player player;
    *(void**)place = *(void**)&player;
    return place;
}

// Releasing the manager itself leaves the shared pool to CleanupAux.
MemoryPoolManager::~MemoryPoolManager() {
}

// Makes a player of the given kind in a block of the pool.
FnAnim* MemoryPoolManager::NewFnAnimAux(AnimTypeId::Type type) {
    FnAnim* animation = (FnAnim*)gMemoryPoolManager->NewBlockByIdxAux(type);
    switch (type) {
    case AnimTypeId::RawPose:
        new (animation) FnRawPoseChannel;
        break;
    case AnimTypeId::RawEvent:
        new (animation) FnRawEventChannel;
        break;
    case AnimTypeId::RawLinear:
        new (animation) FnRawLinearChannel;
        break;
    case AnimTypeId::Cycle:
        new (animation) FnCycle;
        break;
    case AnimTypeId::EventBlend:
        new (animation) FnEventBlender;
        break;
    case AnimTypeId::Graft:
        new (animation) FnGraft;
        break;
    case AnimTypeId::PoseBlend:
        new (animation) FnPoseBlender;
        break;
    case AnimTypeId::PoseMirror:
        new (animation) FnPoseMirror;
        break;
    case AnimTypeId::RunBlend:
        new (animation) FnRunBlender;
        break;
    case AnimTypeId::TurnBlend:
        new (animation) FnTurnBlender;
        break;
    case AnimTypeId::DeltaLerp:
        new (animation) FnDeltaLerpChan;
        break;
    case AnimTypeId::DeltaQuat:
        new (animation) FnDeltaQuatChan;
        break;
    case AnimTypeId::KeyLerp:
        new (animation) FnKeyLerpChan;
        break;
    case AnimTypeId::KeyQuat:
        new (animation) FnKeyQuatChan;
        break;
    case AnimTypeId::Phase:
        new (animation) FnPhaseChan;
        break;
    case AnimTypeId::Compound:
        new (animation) FnCompoundChannel;
        break;
    case AnimTypeId::RawState:
        new (animation) FnRawStateChan;
        break;
    case AnimTypeId::DeltaQuaternion:
        new (animation) FnDeltaQ;
        break;
    case AnimTypeId::DeltaFastQuaternion:
        new (animation) FnDeltaQFast;
        break;
    case AnimTypeId::DeltaSingleQuaternion:
        new (animation) FnDeltaSingleQ;
        break;
    case AnimTypeId::DeltaThreeComponent:
        new (animation) FnDeltaF3;
        break;
    case AnimTypeId::DeltaSingleComponent:
        new (animation) FnDeltaF1;
        break;
    case AnimTypeId::CsisEvent:
        new (animation) FnCsisEventChannel;
        break;
    }
    return animation;
}

// Makes a player for a loaded map and binds the two. The stateless and palette tracks have room
// for their player right before the map, the others get one from the pool.
FnAnim* MemoryPoolManager::NewFnAnimAux(AnimMemoryMap* map) {
    FnAnimWithMap* animation;
    switch (map->GetTypeId()) {
    case AnimTypeId::StatelessQuaternion:
        animation = (FnAnimWithMap*)((char*)map - sizeof(FnStatelessQ));
        break;
    case AnimTypeId::StatelessThreeComponent:
        animation = (FnAnimWithMap*)((char*)map - sizeof(FnStatelessF3));
        break;
    case AnimTypeId::PalettePose:
        animation = (FnAnimWithMap*)((char*)map - sizeof(FnAnimWithMap));
        break;
    default: {
        AnimTypeId id = map->GetTypeId();
        animation = (FnAnimWithMap*)gMemoryPoolManager->NewFnAnimAux(id);
        break;
    }
    }
    animation->SetAnimMemoryMap(map);
    return animation;
}

// Prepares a map that was just loaded, for the kinds that need it.
void MemoryPoolManager::InitAnimMemoryMapAux(AnimMemoryMap* map) {
    switch (map->GetTypeId()) {
    case AnimTypeId::RawPose:
        RawPoseChannel::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::RawEvent:
    case AnimTypeId::RawLinear:
    case AnimTypeId::DeltaLerp:
    case AnimTypeId::DeltaQuat:
    case AnimTypeId::KeyLerp:
    case AnimTypeId::KeyQuat:
    case AnimTypeId::Phase:
        break;
    case AnimTypeId::Compound:
        CompoundChannel::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::RawState:
    case AnimTypeId::DeltaQuaternion:
    case AnimTypeId::DeltaFastQuaternion:
    case AnimTypeId::DeltaSingleQuaternion:
    case AnimTypeId::DeltaThreeComponent:
    case AnimTypeId::DeltaSingleComponent:
        break;
    case AnimTypeId::StatelessQuaternion:
        StatelessQ::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::StatelessThreeComponent:
        StatelessF3::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::CsisEvent:
        break;
    case AnimTypeId::PalettePose:
        PoseAnim::InitAnimMemoryMap(map);
        break;
    }
}

// Bytes already carved out of the pool, including blocks on the free lists.
unsigned int MemoryPoolManager::GetUsedPoolSizeAux() {
    return gPoolNext - gPoolStart;
}

// Reports capacity that has not yet been carved out of the pool.
unsigned int MemoryPoolManager::GetFreePoolSizeAux() {
    return gPoolSize - gMemoryPoolManager->GetUsedPoolSizeAux();
}

// Allocates a channel from the free list for its kind or carves a new slot.
void* MemoryPoolManager::NewBlockByIdxAux(unsigned short index) {
    void* block = gFreeByType[index];
    if (block != 0) {
        gFreeByType[index] = *(void**)block;
    } else {
        unsigned short size = gTypeSizes[index];
        *(void**)gPoolNext = 0;
        gFreeByType[index] = gPoolNext;
        gPoolNext += size;
        block = gFreeByType[index];
        gFreeByType[index] = *(void**)block;
    }
    return block;
}

// Reuses a size-bucket block or reserves a new block with its bucket in the preceding word.
void* MemoryPoolManager::NewBlockAux(unsigned int size) {
    unsigned char index = size >> 4;
    void* block = gFreeBySize[index];
    if (block != 0) {
        gFreeBySize[index] = *(void**)block;
    } else {
        *(unsigned int*)gPoolNext = index;
        block = gPoolNext + sizeof(unsigned int);
        gPoolNext += ((index + 1) << 4) + sizeof(unsigned int);
    }
    return block;
}

// Rewinds the allocation cursor and discards both sets of recycled blocks.
void MemoryPoolManager::ResetPoolAux() {
    gPoolNext = gPoolStart;
    for (int i = 255; i >= 0; i--) {
        gFreeBySize[i] = 0;
    }
    for (int i = 25; i >= 0; i--) {
        gFreeByType[i] = 0;
    }
}

// Reserves the shared animation pool and initializes its allocation state.
void MemoryPoolManager::InitAux(unsigned int size) {
    gPoolSize = size;
    gPoolStart = (char*)EAGLInternal::EAGLMalloc(size, "EAGLAnim Memory Pool");
    gUnk80626E14 = 0;
    gMemoryPoolManager->ResetPoolAux();
}

// Returns the pool's original allocation to EAGL.
void MemoryPoolManager::CleanupAux() {
    EAGLInternal::EAGLFree(gPoolStart, gPoolSize);
}

// Recycles a channel into the free list for its allocation kind.
void MemoryPoolManager::FreeBlockByIdxAux(unsigned short index, void* block) {
    *(void**)block = gFreeByType[index];
    gFreeByType[index] = block;
}

// The size bucket is stored immediately before the data returned to the caller.
void MemoryPoolManager::FreeBlockAux(void* block) {
    unsigned int index = ((unsigned int*)block)[-1];
    *(void**)block = gFreeBySize[index];
    gFreeBySize[index] = block;
}

// The loaded map owns embedded players. Recycle separately allocated players by kind.
void MemoryPoolManager::DeleteFnAnimAux(FnAnim* animation) {
    if (animation->mKind == AnimTypeId::StatelessQuaternion) {
        return;
    }
    if (animation->mKind == AnimTypeId::StatelessThreeComponent) {
        return;
    }
    if (animation->mKind == AnimTypeId::PalettePose) {
        return;
    }
    animation->~FnAnim();
    // The destructor leaves the kind in the block, so it can still be read here.
    gMemoryPoolManager->FreeBlockByIdxAux(animation->mKind, animation);
}

// Unpacks one key of a state track. Fields of 1, 2 and 4 bits share bytes, from the top bit down.
void FnRawStateChan::Decode(unsigned char* key, unsigned char* state) const {
    const RawStateChannel* channel = (const RawStateChannel*)mMap;
    unsigned int value = 0;
    unsigned char bits = 0;
    for (int i = 0; i < channel->mNumFields; ++i) {
        unsigned short packed = channel->mFields[i];
        RawStateChannel::Field field;
        field.mPacking = packed >> 13;
        field.mSize = ((packed >> 11) & 3) + 1;
        field.mOffset = packed;
        switch (field.mPacking) {
        case 5:
            value = *(unsigned int*)key;
            key += 4;
            break;
        case 4:
            value = *(unsigned short*)key;
            key += 2;
            break;
        case 3:
            value = *key;
            key += 1;
            break;
        case 2:
            bits += 4;
            value = (*key >> (8 - bits)) & 15;
            break;
        case 1:
            bits += 2;
            value = (*key >> (8 - bits)) & 3;
            break;
        case 0:
            bits += 1;
            value = (*key >> (8 - bits)) & 1;
            break;
        }
        if (bits > 7) {
            ++key;
            bits = 0;
        }
        switch (field.mSize) {
        case 4:
            *(unsigned int*)(state + field.mOffset) = value;
            break;
        case 2:
            *(unsigned short*)(state + field.mOffset) = value;
            break;
        case 1:
            *(unsigned char*)(state + field.mOffset) = value;
            break;
        }
    }
}

// The state at this time is the last key at or before it. The search starts at the key found the
// time before.
bool FnRawStateChan::EvalState(float time, State* state) {
    RawStateChannel* channel = (RawStateChannel*)mMap;
    int i;
    StateKey key;
    if (time >= *(float*)(channel->GetKeys() + mCurrentKey * channel->GetKeySize())) {
        for (i = mCurrentKey; i < channel->mNumKeys; ++i) {
            key = channel->GetKey(i);
            if (time < *(float*)(key.mData + channel->GetKeySize())) {
                Decode(key.GetState(), (unsigned char*)state);
                mCurrentKey = i;
                return true;
            }
        }
        key = channel->GetKeys() + (channel->mNumKeys - 1) * channel->GetKeySize();
        Decode(key.GetState(), (unsigned char*)state);
        mCurrentKey = channel->mNumKeys - 1;
    } else {
        for (i = mCurrentKey - 1; i >= 0; --i) {
            key = channel->GetKey(i);
            // FAKEMATCH: the state could be read through the key itself.
            StateKey found = key;
            // The time read here is the key's address, so the search stops at its first key.
            if (time >= key.GetTime()) {
                Decode(found.GetState(), (unsigned char*)state);
                mCurrentKey = i;
                return true;
            }
        }
        Decode(channel->GetKeys() + sizeof(float), (unsigned char*)state);
        mCurrentKey = 0;
    }
    return true;
}

// The time of the first key after the given time whose state passes the test.
bool FnRawStateChan::FindTime(const StateTest& test, float time, float& match) {
    RawStateChannel* channel = (RawStateChannel*)mMap;
    for (int i = 0; i < channel->mNumKeys; ++i) {
        StateKey key = channel->GetKey(i);
        float keyTime = *(float*)key.mData;
        if (keyTime <= time) {
            continue;
        }
        unsigned char state[80];
        Decode(key.GetState(), state);
        if (test.Test((const State*)state)) {
            match = keyTime;
            return true;
        }
    }
    return false;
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
        gMemoryPoolManager->InitAnimMemoryMapAux(bank->mAnims[i]);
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
void CompoundChannel::InitAnimMemoryMap(AnimMemoryMap* map) {
    CompoundChannel* channel = (CompoundChannel*)map;
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        gMemoryPoolManager->InitAnimMemoryMapAux(channel->mChildren[i]);
    }
}

// Finds the optional entry for this key in the sorted trailing table.
inline const AttributeBlock::Entry* AttributeBlock::FindAttribute(AttributeId id) const {
    unsigned int wanted = id;
    int low = 0;
    int high = mNumEntries - 1;
    while (low <= high) {
        int middle = (low + high) >> 1;
        unsigned int found = mEntries[middle].id;
        if (wanted > found) {
            low = middle + 1;
        } else if (wanted < found) {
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
    if (entry == 0) {
        return false;
    }
    value = entry->value;
    return true;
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
            gMemoryPoolManager->DeleteFnAnimAux(mChildren[i]);
        }
        gMemoryPoolManager->FreeBlockAux(mChildren);
    }
}

// Rebinds the compound map and releases cached child players before their next use.
void FnCompoundChannel::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    if (mChildren != 0) {
        for (int i = ((const CompoundChannel*)map)->mNumChildren - 1; i >= 0; --i) {
            gMemoryPoolManager->DeleteFnAnimAux(mChildren[i]);
        }
        gMemoryPoolManager->FreeBlockAux(mChildren);
    }
    mChildren = 0;
}

// Plays by seconds instead of frames, when the map says how many frames a second has.
void FnCompoundChannel::UseFPS(bool enabled) {
    mUseFPS = enabled;
    if (mFramesPerSecond == 0 && mUseFPS) {
        GetAttribute(AttributeId::FramesPerSecond, mFramesPerSecond);
    }
}

// The fast quaternion track's length in frames. With a frame list it ends at its last frame.
bool FnDeltaQFast::GetLength(float& length) const {
    const DeltaQFast* channel = (const DeltaQFast*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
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
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
    int numChannels = channel->mData->mNumChannels;
    for (int i = numChannels / 4 - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
    int numChannels = channel->mData->mNumChannels;
    for (int i = numChannels / 4 - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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
        mChildren = (FnAnim**)gMemoryPoolManager->NewBlockAux(channel->mNumChildren * sizeof(*mChildren));
        for (int i = channel->mNumChildren - 1; i >= 0; --i) {
            mChildren[i] = gMemoryPoolManager->NewFnAnimAux(channel->mChildren[i]);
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

// Binds a track. Its flags say how many frames lie between two angles.
void FnPhaseChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    const PhaseChannel* channel = (const PhaseChannel*)map;
    mUnk10 = 0;
    mStartFrame = channel->mStartFrame;
    bool lowFlag = channel->mFlags & 1;
    mFlag14 = !lowFlag;
    unsigned char framesPerAngle;
    if (channel->mFlags & 8) {
        framesPerAngle = 1;
    } else if (channel->mFlags & 16) {
        framesPerAngle = 2;
    } else if (channel->mFlags & 32) {
        framesPerAngle = 4;
    } else {
        framesPerAngle = (channel->mFlags & 64) ? 8 : 1;
    }
    mFramesPerAngle = framesPerAngle;
}

// A loaded track has room for its player, but the player has no dispatch table yet. It gets the
// one of a player made for the purpose.
void StatelessQ::InitAnimMemoryMap(AnimMemoryMap* map) {
    StatelessQ* channel = (StatelessQ*)map;
    PlacePlayer<FnStatelessQ>(map);
    if (channel->mPositionTrack != 0) {
        AnimMemoryMap* positions = (AnimMemoryMap*)channel->mPositionTrack;
        FnStatelessF3* player = PlacePlayer<FnStatelessF3>(positions);
        player->SetAnimMemoryMap(positions);
        channel->mPositionTrack = player;
    }
}

// The same for a three-component track.
void StatelessF3::InitAnimMemoryMap(AnimMemoryMap* map) {
    PlacePlayer<FnStatelessF3>(map);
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

// Plays by seconds instead of frames, when the map says how many frames a second has.
void FnStatelessQ::UseFPS(bool enabled) {
    mUseFPS = enabled;
    if (mFramesPerSecond == 0 && mUseFPS) {
        GetAttribute(AttributeId::FramesPerSecond, mFramesPerSecond);
    }
}

// Plays by seconds instead of frames, when the map says how many frames a second has.
void FnStatelessF3::UseFPS(bool enabled) {
    mUseFPS = enabled;
    if (mFramesPerSecond == 0 && mUseFPS) {
        GetAttribute(AttributeId::FramesPerSecond, mFramesPerSecond);
    }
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

// The same for a palette track. Its player starts only 16 bytes before the map, so the key index
// at the player's end lies on the map's own kind.
void PoseAnim::InitAnimMemoryMap(AnimMemoryMap* map) {
    FnPoseAnim player;
    *(void**)((char*)map - sizeof(FnAnimWithMap)) = *(void**)&player;
}

// A palette track doesn't know its length.
bool FnPoseAnim::GetLength(float& length) const {
    int frames = 0;
    length = frames;
    return true;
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
    mNextKey = mKey = -1;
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
    mNextKey = mKey = -1;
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

// Counts the turn alignments printed so far.
static int gTurnAlignCount = 0;

// How many whole ranges a time lies outside of the range. Past the end the range just finished
// counts too.
static inline int CountCycles(float time, float start, float end) {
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

// Brings a time outside the range back into it, whole ranges at a time.
static inline float WrapTime(float time, float start, float end) {
    float duration = end - start;
    float over;
    int cycles;
    if (time < start) {
        over = start - time;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return end - rest;
    } else if (time >= end) {
        over = time - end;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return start + rest;
    }
    return time;
}

// Quaternions are (x, y, z, w), w the scalar part.

// The rotation a followed by the rotation b. The result can't be one of the inputs.
static inline void QuatMultiply(const COORD4* a, const COORD4* b, COORD4* result) {
    result->x = a->x * b->w - a->y * b->z + a->z * b->y + a->w * b->x;
    result->y = a->x * b->z + a->y * b->w - a->z * b->x + a->w * b->y;
    result->z = -a->x * b->y + a->y * b->x + a->z * b->w + a->w * b->z;
    result->w = -a->x * b->x - a->y * b->y - a->z * b->z + a->w * b->w;
}

// Turns a point by a rotation.
static inline void QuatRotatePoint(const COORD4& q, const COORD4& point, COORD4& result) {
    float x2 = q.x + q.x;
    float y2 = q.y + q.y;
    float z2 = q.z + q.z;
    float wx = q.w * x2;
    float wy = q.w * y2;
    float wz = q.w * z2;
    float xx = q.x * x2;
    float xy = q.x * y2;
    float xz = q.x * z2;
    float yy = q.y * y2;
    float yz = q.y * z2;
    float zz = q.z * z2;

    result.x = point.x * (1.0f - (yy + zz)) + point.y * (xy - wz) + point.z * (xz + wy);
    result.y = point.x * (xy + wz) + point.y * (1.0f - (xx + zz)) + point.z * (yz - wx);
    result.z = point.x * (xz - wy) + point.y * (yz + wx) + point.z * (1.0f - (xx + yy));
    result.w = 1.0f;
}

// The rotation about the y axis that takes one ground direction to another.
static inline void QuatFromFacings(const float* from, const float* to, COORD4& result) {
    float cosine = (from[0] * to[0] + from[1] * to[1]) /
                   (sqrtf(from[0] * from[0] + from[1] * from[1]) *
                    sqrtf(to[0] * to[0] + to[1] * to[1]));
    float half = (cosine + 1.0f) * 0.5f;
    result.x = 0.0f;
    result.y = sqrtf(1.0f - half);
    result.z = 0.0f;
    result.w = sqrtf(half);
    if (from[0] * to[1] - from[1] * to[0] > 0.0f) {
        result.y = -result.y;
    }
}

// Starts with no runs and no turn collected.
FnRunBlender::FnRunBlender() {
    mPoseMaps = 0;
    mPhaseTracks = 0;
    mVelocityMaps = 0;
    mWeight = 0.0f;
    mNumRuns = 0;
    mRunIndex = -100;
    mFrequency = 1.0f;
    mTime = 0.0f;
    mTimeOffset = 0.0f;
    mCycle = -100;
    mAlignReady = 0;
    mUnk7C = 0;
    mPoses[0] = 0;
    mPoses[1] = 0;
    mVelocities[0] = 0;
    mVelocities[1] = 0;
    mKind = AnimTypeId::RunBlend;
}

// Gives back the players of the two runs in use, the shared pose memory and the lists of tracks.
FnRunBlender::~FnRunBlender() {
    if (mPoses[0] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mPoses[0]);
    }
    if (mPoses[1] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mPoses[1]);
    }
    if (mVelocities[0] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mVelocities[0]);
    }
    if (mVelocities[1] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mVelocities[1]);
    }
    if (mNumRuns != 0) {
        ScratchBuffer::GetScratchBuffer(0).FreeBuffer();
    }
    if (mPoseMaps != 0) {
        gMemoryPoolManager->FreeBlockAux(mPoseMaps);
    }
    if (mPhaseTracks != 0) {
        gMemoryPoolManager->FreeBlockAux(mPhaseTracks);
    }
    if (mVelocityMaps != 0) {
        gMemoryPoolManager->FreeBlockAux(mVelocityMaps);
    }
    if (mUnk7C != 0) {
        gMemoryPoolManager->FreeBlockAux(mUnk7C);
    }
}

// The pose of the run at this time: both runs at the same point of their stride, mixed by the
// weight, then turned by the turn of the cycles before.
bool FnRunBlender::EvalSQT(float time, float* pose, const BoneMask*) {
    mTime = time;
    if (mPoses[0] == 0) {
        SetWeight(0.0f);
    }
    time += mTimeOffset;
    float time0 = mFrequency * mStepLengths[0] * time + mStartFrames[0];
    float time1 = mFrequency * mStepLengths[1] * time + mStartFrames[1];
    int cycle = CountCycles(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
    time0 = WrapTime(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
    time1 = WrapTime(time1, 0.0f, mPhaseTracks[mRunIndex + 1]->mNumFrames - 1);
    mSkeleton->GetStillPose(pose, 0);
    if (!mPoses[0]->EvalSQT(time0, pose, 0)) {
        return false;
    }
    if (mWeight != 0.0f) {
        float* second = (float*)ScratchBuffer::GetScratchBuffer(0).mBuffer;
        mSkeleton->GetStillPose(second, 0);
        if (!mPoses[1]->EvalSQT(time1, second, 0)) {
            return false;
        }
        FnPoseBlender::Blend(mSkeleton->GetBoneCount(), mWeight, pose, second, pose, 0);
    }
    AlignCycleBeginEnd(cycle);
    AlignRootQ(pose);
    return true;
}

// Picks the two runs on either side of the weight. Its whole part is the index of the first run,
// its fraction how much the second one counts. A run that stays in use keeps its players. The time
// offset moves along, so that the feet stay where they are in the step.
void FnRunBlender::SetWeight(float weight) {
    int index = (int)weight;
    if (index < 0) {
        index = 0;
    }
    if (index >= mNumRuns - 1) {
        index = mNumRuns - 2;
    }
    mWeight = weight - index;
    float oldFrequency;
    if (index == mRunIndex) {
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    } else {
        if (index == mRunIndex + 1) {
            gMemoryPoolManager->DeleteFnAnimAux(mPoses[0]);
            mPoses[0] = mPoses[1];
            mPoses[1] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index + 1]);
        } else if (index == mRunIndex - 1) {
            gMemoryPoolManager->DeleteFnAnimAux(mPoses[1]);
            mPoses[1] = mPoses[0];
            mPoses[0] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index]);
        } else {
            if (mPoses[0] != 0) {
                gMemoryPoolManager->DeleteFnAnimAux(mPoses[0]);
            }
            if (mPoses[1] != 0) {
                gMemoryPoolManager->DeleteFnAnimAux(mPoses[1]);
            }
            mPoses[0] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index]);
            mPoses[1] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index + 1]);
        }
        if (mVelocityMaps != 0) {
            if (index == mRunIndex + 1) {
                gMemoryPoolManager->DeleteFnAnimAux(mVelocities[0]);
                mVelocities[0] = mVelocities[1];
                mVelocities[1] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index + 1]);
            } else if (index == mRunIndex - 1) {
                gMemoryPoolManager->DeleteFnAnimAux(mVelocities[1]);
                mVelocities[1] = mVelocities[0];
                mVelocities[0] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index]);
            } else {
                if (mVelocities[0] != 0) {
                    gMemoryPoolManager->DeleteFnAnimAux(mVelocities[0]);
                }
                if (mVelocities[1] != 0) {
                    gMemoryPoolManager->DeleteFnAnimAux(mVelocities[1]);
                }
                mVelocities[0] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index]);
                mVelocities[1] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index + 1]);
            }
        }
        if (mPhaseTracks[index]->mFlags & 1) {
            mStartFrames[0] = mPhaseTracks[index]->mStartFrame;
        } else {
            mStartFrames[0] = mPhaseTracks[index]->mStartFrame + mPhaseTracks[index]->mStepLengths[0];
        }
        mStartFrames[1] = mPhaseTracks[index + 1]->mStartFrame;
        if ((mPhaseTracks[index + 1]->mFlags & 1) == 0) {
            mStartFrames[1] += mPhaseTracks[index + 1]->mStepLengths[0];
        }
        mRunIndex = index;
        mStepLengths[0] =
            (mPhaseTracks[index]->mStepLengths[0] + mPhaseTracks[index]->mStepLengths[1]) * 0.5f;
        mStepLengths[1] = (mPhaseTracks[index + 1]->mStepLengths[0] +
                           mPhaseTracks[index + 1]->mStepLengths[1]) *
                          0.5f;
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    }
}

// The ground speed of the run at this time, turned by the turn of the cycles before. Fails when
// the set has no speed tracks.
bool FnRunBlender::EvalVel2D(float time, float* velocity) {
    mTime = time;
    if (mVelocityMaps != 0) {
        if (mVelocities[0] == 0) {
            SetWeight(0.0f);
        }
        time += mTimeOffset;
        float time0 = mFrequency * mStepLengths[0] * time + mStartFrames[0];
        float time1 = mFrequency * mStepLengths[1] * time + mStartFrames[1];
        int cycle = ::EAGLAnim::CountCycles(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
        time0 = ::EAGLAnim::WrapTime(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
        time1 = ::EAGLAnim::WrapTime(time1, 0.0f, mPhaseTracks[mRunIndex + 1]->mNumFrames - 1);
        if (!BlendVel2D(time0, time1, velocity)) {
            return false;
        }
        AlignCycleBeginEnd(cycle);
        AlignVel2D(velocity);
        return true;
    }
    return false;
}

// Finds the time at which the run reaches a point of the stride, going the same way as the input.
// When it never does, the closest whole frame is the answer.
bool FnRunBlender::FindMatchTime(const MatchPhaseInput& input, float& time) const {
    int step = 1;
    float target = input.mPhase;
    float direction = input.mDirection;
    PhaseValue phase;
    int numFrames =
        (int)(2.0f * (mStepLengths[0] + mWeight * (mStepLengths[1] - mStepLengths[0])));
    // FAKEMATCH: nothing reads the step as a time.
    float stepTime = step;
    if (input.mMaxTime > 0.0f && input.mMaxTime < numFrames) {
        numFrames = (int)input.mMaxTime + 1;
    }
    ((FnRunBlender*)this)->EvalPhase(0.0f, phase);
    float last = phase.mValue;
    float best = target - last;
    if (best < 0.0f) {
        best = -best;
    }
    int bestFrame = 0;
    for (int i = step; i < numFrames; i += step) {
        ((FnRunBlender*)this)->EvalPhase(i, phase);
        float current = phase.mValue;
        if (last <= target && target <= current && (current - last) * direction >= 0.0f) {
            if (current - last != 0.0f) {
                time = ((target - last) / (current - last) + (i - 1)) * step;
            } else {
                time = (i - 1 + 0.5f) * step;
            }
            return true;
        }
        float difference = target - phase.mValue;
        if (difference < 0.0f) {
            difference = -difference;
        }
        if (difference < best) {
            best = difference;
            bestFrame = i;
        }
        last = current;
    }
    time = bestFrame;
    return true;
}

// The track of a cycle starts facing the same way every time, so when a cycle ends the way it
// turned the runner is added to mAlignQ, or taken off again when time runs backwards.
void FnRunBlender::AlignCycleBeginEnd(int cycle) {
    if (mAlignReady == 0) {
        mCycle = -1;
        mAlignQ.x = 0.0f;
        mAlignQ.y = 0.0f;
        mAlignQ.z = 0.0f;
        mAlignQ.w = 1.0f;
        mAlignReady = 1;
    } else if (mCycle != cycle) {
        COORD4 turn;
        COORD4 sum;
        float start[2];
        float end[2];
        BlendFacing(0.0f, 0.0f, start);
        BlendFacing(mPhaseTracks[mRunIndex]->mNumFrames - 1,
                    mPhaseTracks[mRunIndex + 1]->mNumFrames - 1, end);
        QuatFromFacings(start, end, turn);
        if (mCycle - 1 == cycle) {
            turn.y = -turn.y;
        }
        QuatMultiply(&mAlignQ, &turn, &sum);
        mAlignQ = sum;
        mCycle = cycle;
    }
}

// Turns a ground speed by the turn of the cycles before.
void FnRunBlender::AlignVel2D(float* velocity) const {
    COORD4 speed;
    COORD4 turned;
    speed.x = velocity[0];
    speed.y = 0.0f;
    speed.z = velocity[1];
    speed.w = 1.0f;
    QuatRotatePoint(mAlignQ, speed, turned);
    velocity[0] = turned.x;
    velocity[1] = turned.z;
}

// Mixes the two ground speeds by the weight. The mix of two directions is shorter than the
// directions themselves, so its length is set to the mix of the two lengths.
bool FnRunBlender::BlendVel2D(float time0, float time1, float* velocity) const {
    float first[2];
    float second[2];
    if (!mVelocities[0]->EvalVel2D(time0, first)) {
        return false;
    }
    if (mWeight != 0.0f) {
        if (!mVelocities[1]->EvalVel2D(time1, second)) {
            return false;
        }
        float firstWeight = 1.0f - mWeight;
        velocity[0] = mWeight * second[0] + firstWeight * first[0];
        velocity[1] = mWeight * second[1] + firstWeight * first[1];
        float speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
        if (speed != 0.0f) {
            float secondSpeed = sqrtf(second[0] * second[0] + second[1] * second[1]);
            float firstSpeed = sqrtf(first[0] * first[0] + first[1] * first[1]);
            float scale = (mWeight * secondSpeed + firstWeight * firstSpeed) / speed;
            velocity[0] *= scale;
            velocity[1] *= scale;
        }
    } else {
        velocity[0] = first[0];
        velocity[1] = first[1];
    }
    return true;
}

// Which way the root faces at these times of the two runs, as a ground direction.
bool FnRunBlender::BlendFacing(float time0, float time1, float* facing) const {
    float* pose = (float*)ScratchBuffer::GetScratchBuffer(0).mBuffer;
    if (!mPoses[0]->EvalSQT(time0, pose, 0)) {
        return false;
    }
    COORD4 first = *(COORD4*)&pose[4];
    COORD4 second;
    COORD4 root;
    if (mWeight != 0.0f) {
        mSkeleton->GetStillPose(pose, 0);
        if (!mPoses[1]->EvalSQT(time1, pose, 0)) {
            return false;
        }
        second = *(COORD4*)&pose[4];
        QuatBlend(first, second, mWeight, root);
    } else {
        root = first;
    }
    COORD4 axis = {0.0f, 1.0f, 0.0f, 1.0f};
    COORD4 turned;
    QuatRotatePoint(root, axis, turned);
    facing[0] = turned.x;
    facing[1] = turned.z;
    return true;
}

// The rotation of the root at these times of the two runs. When a run has no pose the result is
// left alone.
void FnRunBlender::ComputeRootQ(float time0, float time1, COORD4& root) const {
    float* pose = (float*)ScratchBuffer::GetScratchBuffer(0).mBuffer;
    if (!mPoses[0]->EvalSQT(time0, pose, 0)) {
        return;
    }
    COORD4 first = *(COORD4*)&pose[4];
    if (mWeight != 0.0f) {
        mSkeleton->GetStillPose(pose, 0);
        if (!mPoses[1]->EvalSQT(time1, pose, 0)) {
            return;
        }
        COORD4 second = *(COORD4*)&pose[4];
        QuatBlend(first, second, mWeight, root);
    } else {
        root = first;
    }
}

// Turns the pose's root by the turn of the cycles before. The rotation follows the root's scale.
void FnRunBlender::AlignRootQ(float* pose) const {
    COORD4 turned;
    QuatMultiply((COORD4*)&pose[4], &mAlignQ, &turned);
    *(COORD4*)&pose[4] = turned;
}

// Brings a time outside the range back into it, whole ranges at a time.
float FnRunBlender::WrapTime(float time, float start, float end) const {
    float duration = end - start;
    float over;
    int cycles;
    if (time < start) {
        over = start - time;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return end - rest;
    } else if (time >= end) {
        over = time - end;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return start + rest;
    }
    return time;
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

// How many steps the blended run takes in a frame.
float FnRunBlender::GetFrequency() const {
    return mFrequency;
}

// Samples the root rotation at the start of the run blend.
void FnRunBlender::ComputeStartRootQ(COORD4& root) const {
    ComputeRootQ(0.0f, 0.0f, root);
}

// Samples the root rotation at the final frame of each selected track.
void FnRunBlender::ComputeEndRootQ(COORD4& root) const {
    const PhaseChannel* first = mPhaseTracks[mRunIndex];
    const PhaseChannel* second = mPhaseTracks[mRunIndex + 1];
    ComputeRootQ(first->mNumFrames - 1, second->mNumFrames - 1, root);
}

// Starts with no runs and no turn collected.
FnTurnBlender::FnTurnBlender() {
    mRunBlenders = 0;
    mWeight = 0.0f;
    mNumRunBlenders = 0;
    mRunIndex = -100;
    mFrequency = 1.0f;
    mTime = 0.0f;
    mTimeOffset = 0.0f;
    mCycle = -100;
    mAlignReady = 0;
    mRuns[0] = 0;
    mRuns[1] = 0;
    mKind = AnimTypeId::TurnBlend;
}

// Gives back the shared pose memory and the list of run blenders. The run blenders themselves
// belong to someone else.
FnTurnBlender::~FnTurnBlender() {
    if (mNumRunBlenders != 0) {
        ScratchBuffer::GetScratchBuffer(1).FreeBuffer();
    }
    if (mRunBlenders != 0) {
        gMemoryPoolManager->FreeBlockAux(mRunBlenders);
    }
}

// Picks the two run blenders on either side of the weight. Its whole part is the index of the
// first, its fraction how much the second one counts. The time offset moves along, so that the
// feet stay where they are in the step.
void FnTurnBlender::SetWeight(float weight) {
    int index = (int)weight;
    if (index < 0) {
        index = 0;
    }
    if (index >= mNumRunBlenders - 1) {
        index = mNumRunBlenders - 2;
    }
    mWeight = weight - index;
    float oldFrequency;
    if (index == mRunIndex) {
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    } else {
        if (index == mRunIndex + 1) {
            mRuns[0] = mRuns[1];
            mRuns[1] = mRunBlenders[index + 1];
        } else if (index == mRunIndex - 1) {
            mRuns[1] = mRuns[0];
            mRuns[0] = mRunBlenders[index];
        } else {
            mRuns[0] = mRunBlenders[index];
            mRuns[1] = mRunBlenders[index + 1];
        }
        mRunIndex = index;
        FnRunBlender* run = mRunBlenders[mRunIndex];
        mStepLengths[0] = 1.0f / run->GetFrequency();
        mTimeOffsets[0] = run->GetTimeOffset();
        run = mRunBlenders[mRunIndex + 1];
        mStepLengths[1] = 1.0f / run->GetFrequency();
        mTimeOffsets[1] = run->GetTimeOffset();
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    }
}

// The pose of the turn at this time: both run blenders at the same point of their stride, mixed
// by the weight, then turned by the turn of the cycles before.
bool FnTurnBlender::EvalSQT(float time, float* pose, const BoneMask*) {
    mTime = time;
    if (mRuns[0] == 0) {
        SetWeight(0.0f);
    }
    time += mTimeOffset;
    int cycle = CountCycles(time, 0.0f, 2.0f / mFrequency);
    float time0 = mFrequency * mStepLengths[0] * time;
    float time1 = mFrequency * mStepLengths[1] * time;
    time0 = WrapTime(time0, 0.0f, 2.0f * mStepLengths[0]) - mTimeOffsets[0];
    time1 = WrapTime(time1, 0.0f, 2.0f * mStepLengths[1]) - mTimeOffsets[1];
    mSkeleton->GetStillPose(pose, 0);
    if (!mRuns[0]->EvalSQT(time0, pose, 0)) {
        return false;
    }
    if (mWeight != 0.0f) {
        float* second = (float*)ScratchBuffer::GetScratchBuffer(1).mBuffer;
        mSkeleton->GetStillPose(second, 0);
        if (!mRuns[1]->EvalSQT(time1, second, 0)) {
            return false;
        }
        FnPoseBlender::Blend(mSkeleton->GetBoneCount(), mWeight, pose, second, pose, 0);
    }
    AlignCycleBeginEnd(cycle);
    AlignRootQ(pose);
    return true;
}

// The ground speed of the turn at this time, turned by the turn of the cycles before. The numbers
// it prints are EA's.
bool FnTurnBlender::EvalVel2D(float time, float* velocity) {
    mTime = time;
    if (mRuns[0] == 0) {
        SetWeight(0.0f);
    }
    time += mTimeOffset;
    int cycle = CountCycles(time, 0.0f, 2.0f / mFrequency);
    printf("currTime: %g  offset: %g   cycle: %g\n", time, mTimeOffset, 1.0f / mFrequency);
    printf("offset0: %g  offset1: %g\n", mTimeOffsets[0], mTimeOffsets[1]);
    printf("cycle0: %g  cycle1: %g\n", mStepLengths[0], mStepLengths[1]);
    float time0 = mFrequency * mStepLengths[0] * time;
    float time1 = mFrequency * mStepLengths[1] * time;
    printf("before offset t0: %g  t1: %g\n", time0, time1);
    time0 = WrapTime(time0, 0.0f, 2.0f * mStepLengths[0]) - mTimeOffsets[0];
    time1 = WrapTime(time1, 0.0f, 2.0f * mStepLengths[1]) - mTimeOffsets[1];
    if (!BlendVel2D(time0, time1, velocity)) {
        return false;
    }
    AlignCycleBeginEnd(cycle);
    AlignVel2D(velocity);
    return true;
}

// Mixes the two ground speeds by the weight. The mix of two directions is shorter than the
// directions themselves, so its length is set to the mix of the two lengths.
bool FnTurnBlender::BlendVel2D(float time0, float time1, float* velocity) const {
    float first[2];
    float second[2];
    if (!mRuns[0]->EvalVel2D(time0, first)) {
        return false;
    }
    if (mWeight != 0.0f) {
        if (!mRuns[1]->EvalVel2D(time1, second)) {
            return false;
        }
        float firstWeight = 1.0f - mWeight;
        velocity[0] = mWeight * second[0] + firstWeight * first[0];
        velocity[1] = mWeight * second[1] + firstWeight * first[1];
        float speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
        if (speed != 0.0f) {
            float secondSpeed = sqrtf(second[0] * second[0] + second[1] * second[1]);
            float firstSpeed = sqrtf(first[0] * first[0] + first[1] * first[1]);
            float scale = (mWeight * secondSpeed + firstWeight * firstSpeed) / speed;
            velocity[0] *= scale;
            velocity[1] *= scale;
        }
    } else {
        velocity[0] = first[0];
        velocity[1] = first[1];
    }
    return true;
}

// The track of a cycle starts facing the same way every time, so when a cycle ends the way it
// turned the runner is added to mAlignQ, or taken off again when time runs backwards.
void FnTurnBlender::AlignCycleBeginEnd(int cycle) {
    if (mAlignReady == 0) {
        mCycle = -1;
        mAlignQ.x = 0.0f;
        mAlignQ.y = 0.0f;
        mAlignQ.z = 0.0f;
        mAlignQ.w = 1.0f;
        mAlignReady = 1;
    } else if (mCycle != cycle) {
        COORD4 turn;
        COORD4 sum;
        float start[2];
        float end[2];
        ComputeStartFacing(start);
        ComputeEndFacing(end);
        QuatFromFacings(start, end, turn);
        if (mCycle - 1 == cycle) {
            turn.y = -turn.y;
        }
        QuatMultiply(&mAlignQ, &turn, &sum);
        mAlignQ = sum;
        mCycle = cycle;
        printf("turn align[%d] Q: %g %g %g %g\n\n", gTurnAlignCount++, mAlignQ.x, mAlignQ.y,
               mAlignQ.z, mAlignQ.w);
    }
}

// Turns a ground speed by the turn of the cycles before.
void FnTurnBlender::AlignVel2D(float* velocity) const {
    COORD4 speed;
    COORD4 turned;
    speed.x = velocity[0];
    speed.y = 0.0f;
    speed.z = velocity[1];
    speed.w = 1.0f;
    QuatRotatePoint(mAlignQ, speed, turned);
    velocity[0] = turned.x;
    velocity[1] = turned.z;
}

// Which way the root faces when the blend starts, as a ground direction.
bool FnTurnBlender::ComputeStartFacing(float* facing) const {
    COORD4 first;
    COORD4 second;
    COORD4 root;
    mRuns[0]->ComputeStartRootQ(first);
    mRuns[1]->ComputeStartRootQ(second);
    QuatBlend(first, second, mWeight, root);
    COORD4 axis = {0.0f, 1.0f, 0.0f, 1.0f};
    COORD4 turned;
    QuatRotatePoint(root, axis, turned);
    facing[0] = turned.x;
    facing[1] = turned.z;
    printf("Facing: %g %g\n", facing[0], facing[1]);
    return true;
}

// Which way the root faces when the blend ends, as a ground direction.
bool FnTurnBlender::ComputeEndFacing(float* facing) const {
    COORD4 first;
    COORD4 second;
    COORD4 root;
    mRuns[0]->ComputeEndRootQ(first);
    mRuns[1]->ComputeEndRootQ(second);
    QuatBlend(first, second, mWeight, root);
    COORD4 axis = {0.0f, 1.0f, 0.0f, 1.0f};
    COORD4 turned;
    QuatRotatePoint(root, axis, turned);
    facing[0] = turned.x;
    facing[1] = turned.z;
    printf("Facing: %g %g\n", facing[0], facing[1]);
    return true;
}

// Turns the pose's root by the turn of the cycles before. The rotation follows the root's scale.
void FnTurnBlender::AlignRootQ(float* pose) const {
    COORD4 turned;
    QuatMultiply((COORD4*)&pose[4], &mAlignQ, &turned);
    *(COORD4*)&pose[4] = turned;
}

// Brings a time outside the range back into it, whole ranges at a time.
float FnTurnBlender::WrapTime(float time, float start, float end) const {
    float duration = end - start;
    float over;
    int cycles;
    if (time < start) {
        over = start - time;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return end - rest;
    } else if (time >= end) {
        over = time - end;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return start + rest;
    }
    return time;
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
        int bone = channel->mComponentOffsets[i] / FLOATS_PER_BONE;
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
            gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
            mSampleBuffer =
                (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
        }
    } else {
        mSampleBuffer =
            (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
    }
    mMap = map;
    mCachedFrame = -1;
}

// Reports the loaded delta track duration in frames.
bool FnDeltaChan::GetLength(float& length) const {
    length = ((const DeltaPlaybackMap*)mMap)->GetNumFrames();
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
    mSampleBuffer = mCurrentSamples =
        (COORD4*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(COORD4));
    mNextSampleBuffer = mNextSamples =
        (COORD4*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(COORD4));
    mDecodeTable = (DecodeParameters*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(DecodeParameters));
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
    : mKey(-1), mSampleBuffer(0), mCurrentSamples(0), mNextKey(-1),
      mNextSampleBuffer(0), mNextSamples(0) {
    mKind = AnimTypeId::DeltaThreeComponent;
}

// Releases the three allocations made for delta sample decoding.
FnDeltaF3::~FnDeltaF3() {
    if (mCurrentSamples != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mNextSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mDecodeTable);
    }
}

// Reserve both sample buffers and expand the packed channel parameters.
void FnDeltaF1::InitBuffersAsRequired() {
    const DeltaF1* channel = (const DeltaF1*)mMap;
    if (channel->mNumBoneOffsets == 0) {
        return;
    }
    mSampleBuffer = mCurrentSamples =
        (float*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(float));
    mNextSampleBuffer = mNextSamples =
        (float*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(float));
    mDecodeTable = (DecodeParameters*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(DecodeParameters));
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
    : mKey(-1), mSampleBuffer(0), mCurrentSamples(0), mNextKey(-1),
      mNextSampleBuffer(0), mNextSamples(0) {
    mKind = AnimTypeId::DeltaSingleComponent;
}

// Releases the three allocations made for delta sample decoding.
FnDeltaF1::~FnDeltaF1() {
    if (mCurrentSamples != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mNextSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mDecodeTable);
    }
}

// Starts the delta player with an empty sample cache.
FnDeltaQ::FnDeltaQ()
    : mRanges(0), mBins(0), mBinSize(-1), mKey(-1), mSampleBuffer(0), mRotations(0),
      mConstBones(0), mConstRotations(0) {
    mKind = AnimTypeId::DeltaQuaternion;
}

// Gives the player's owned decode storage back to the pool.
FnDeltaQ::~FnDeltaQ() {
    if (mSampleBuffer != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
    }
}

// Starts the delta player with an empty sample cache.
FnDeltaSingleQ::FnDeltaSingleQ()
    : mRanges(0), mBins(0), mBinSize(-1), mKey(-1), mSampleBuffer(0), mRotations(0), mBefore(0),
      mAfter(0) {
    mKind = AnimTypeId::DeltaSingleQuaternion;
}

// Gives the player's owned decode storage back to the pool.
FnDeltaSingleQ::~FnDeltaSingleQ() {
    if (mSampleBuffer != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mBefore);
        gMemoryPoolManager->FreeBlockAux(mAfter);
    }
}

// Starts the delta player with an empty sample cache.
FnDeltaChan::FnDeltaChan()
    : mCachedFrame(-1), mSampleBuffer(0), mIndexedBoneCount(0), mIndexedBones(0), mCachedMask(0) {
}

// Gives the player's owned decode storage back to the pool.
inline FnDeltaChan::~FnDeltaChan() {
    if (mSampleBuffer != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
    }
    if (mIndexedBones != 0) {
        gMemoryPoolManager->FreeBlockAux(mIndexedBones);
    }
}

// Starts fast quaternion playback with no bound map or decoded samples.
FnDeltaQFast::FnDeltaQFast()
    : mScales(0), mBins(0), mBinSize(-1), mKey(-1), mUnk20(0), mRotations(0), mNextKey(-1),
      mUnk2C(0), mNextRotations(0), mConstBones(0), mConstRotations(0), mCachedMask(0) {
    mKind = AnimTypeId::DeltaFastQuaternion;
}

// Returns the allocation that backs the fast player's sample buffers.
FnDeltaQFast::~FnDeltaQFast() {
    if (mScales != 0) {
        gMemoryPoolManager->FreeBlockAux(mScales);
    }
}

// Releases the separately allocated keyed samples and selected bone indices.
inline FnKeyDeltaChan::~FnKeyDeltaChan() {
    if (mSampleBuffer != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
    }
    if (mIndexedBones != 0) {
        gMemoryPoolManager->FreeBlockAux(mIndexedBones);
    }
}

// Binds a keyed map and retains the decode buffer when it has spare capacity.
void FnKeyDeltaChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    const KeyDeltaMap* delta = (const KeyDeltaMap*)map;
    if (mSampleBuffer != 0) {
        int requested = delta->mData->mNumChannels;
        int previous = ((const KeyDeltaMap*)mMap)->mData->mNumChannels;
        if (requested >= previous) {
            gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
            mSampleBuffer =
                (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
        }
    } else {
        mSampleBuffer =
            (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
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

// Where blending two frames keeps the bone of the earlier one: a rotation, then a translation.
static float gEarlierBone[8];

static inline float DegToRad(float degrees) {
    return degrees * 0.017453292f;
}

// Turns three angles about x, y and z into a rotation.
static inline void EulerToQuat(const float* angles, float* quat) {
    float x = angles[0] * 0.5f;
    float y = angles[1] * 0.5f;
    float z = angles[2] * 0.5f;
    float cosX = cosf(x);
    float cosY = cosf(y);
    float cosZ = cosf(z);
    float sinX = sinf(x);
    float sinY = sinf(y);
    float sinZ = sinf(z);
    float cosXCosZ = cosX * cosZ;
    float sinXCosZ = sinX * cosZ;
    float cosXSinZ = cosX * sinZ;
    float sinXSinZ = sinX * sinZ;
    quat[0] = cosY * sinXCosZ - sinY * cosXSinZ;
    quat[1] = cosY * sinXSinZ + sinY * cosXCosZ;
    quat[2] = cosY * cosXSinZ - sinY * sinXCosZ;
    quat[3] = cosY * cosXCosZ + sinY * sinXSinZ;
}

// Reads a rotation stored as three angles in degrees.
inline void EulF3(float*& data, float* bone) {
    float angles[3];
    angles[0] = DegToRad(*data++);
    angles[1] = DegToRad(*data++);
    angles[2] = DegToRad(*data++);
    EulerToQuat(angles, bone);
}

// Reads a rotation stored as it is.
inline void QuatF4(float*& data, float* bone) {
    bone[0] = *data++;
    bone[1] = *data++;
    bone[2] = *data++;
    bone[3] = *data++;
}

// Reads a translation.
inline void TranF3(float*& data, float* bone) {
    bone[4] = *data++;
    bone[5] = *data++;
    bone[6] = *data++;
}

// Reads a rotation stored as angles from two frames and blends them.
inline void EulF3Interp(float weight, float*& data, float*& nextData, float* bone) {
    EulF3(data, gEarlierBone);
    EulF3(nextData, bone);
    QuatBlend(*(COORD4*)gEarlierBone, *(COORD4*)bone, weight, *(COORD4*)bone);
}

// The same for a rotation stored as it is.
inline void QuatF4Interp(float weight, float*& data, float*& nextData, float* bone) {
    QuatF4(data, gEarlierBone);
    QuatF4(nextData, bone);
    QuatBlend(*(COORD4*)gEarlierBone, *(COORD4*)bone, weight, *(COORD4*)bone);
}

// The same for a translation.
inline void TranF3Interp(float weight, float*& data, float*& nextData, float* bone) {
    TranF3(data, gEarlierBone);
    TranF3(nextData, bone);
    const float* from = gEarlierBone + 4;
    float* translation = bone + 4;
    translation[0] = weight * (translation[0] - from[0]) + from[0];
    translation[1] = weight * (translation[1] - from[1]) + from[1];
    translation[2] = weight * (translation[2] - from[2]) + from[2];
}

// Replaces the kinds of value listed for each bone with the functions that read them.
void RawPoseChannel::InitAnimMemoryMap(AnimMemoryMap* map) {
    RawPoseChannel* channel = (RawPoseChannel*)map;
    int numWords = channel->mNumLayoutWords;
    Layout* layout = channel->mLayout;
    int count;
    int i = 0;
    while (i < numWords) {
        count = layout->mCount;
        layout++;
        i++;
        for (int j = 0; j < count; j++) {
            i++;
            switch (layout->mType) {
            case EUL_F3:
                layout->mRead = EulF3;
                break;
            case QUAT_F4:
                layout->mRead = QuatF4;
                break;
            case TRAN_F3:
                layout->mRead = TranF3;
                break;
            default:
                printf("Bad signature channel type\n");
                break;
            }
            layout++;
        }
    }
    Layout* readLayout = channel->mLayout;
    layout = readLayout + channel->mNumLayoutWords;
    i = 0;
    while (i < numWords) {
        count = layout->mCount;
        layout++;
        i++;
        for (int j = 0; j < count; j++) {
            i++;
            switch (layout->mType) {
            case EUL_F3:
                layout->mBlend = EulF3Interp;
                break;
            case QUAT_F4:
                layout->mBlend = QuatF4Interp;
                break;
            case TRAN_F3:
                layout->mBlend = TranF3Interp;
                break;
            default:
                printf("Bad signature channel type\n");
                break;
            }
            layout++;
        }
    }
}

// The pose at a time, blended from the frames around it when asked to.
void RawPoseChannel::Eval(float time, float* pose, bool interpolate, const BoneMask* mask) {
    int count;
    int i;
    BlendFunction blend;
    int frame = (int)time;
    if (frame < 0) {
        EvalFrame(0, pose, mask);
    } else if (frame >= mNumFrames - 1) {
        EvalFrame(mNumFrames - 1, pose, mask);
    } else {
        float weight = time - frame;
        if (weight != 0.0f && interpolate) {
            Layout* readLayout = mLayout;
            Layout* layout = readLayout + mNumLayoutWords;
            float* bone = pose;
            float* data = (float*)(layout + mNumLayoutWords) + frame * mFrameSize;
            float* nextData = (float*)(layout + mNumLayoutWords) + (frame + 1) * mFrameSize;
            Layout* end = layout + mNumLayoutWords;
            if (mask == 0) {
                while (layout < end) {
                    count = (layout++)->mCount;
                    for (i = 0; i < count; i++) {
                        blend = (layout++)->mBlend;
                        blend(weight, data, nextData, bone + 4);
                    }
                    bone += FLOATS_PER_BONE;
                }
            } else {
                int index = 0;
                while (layout < end) {
                    count = (layout++)->mCount;
                    if (mask->IsBoneSet(index)) {
                        for (i = 0; i < count; i++) {
                            blend = (layout++)->mBlend;
                            blend(weight, data, nextData, bone + 4);
                        }
                    } else {
                        for (i = 0; i < count; i++) {
                            blend = (layout++)->mBlend;
                            if (blend == EulF3Interp || blend == TranF3Interp) {
                                data += 3;
                                nextData += 3;
                            } else if (blend == QuatF4Interp) {
                                data += 4;
                                nextData += 4;
                            }
                        }
                    }
                    bone += FLOATS_PER_BONE;
                    index++;
                }
            }
        } else {
            EvalFrame(frame, pose, mask);
        }
    }
}

// The pose of one stored frame.
void RawPoseChannel::EvalFrame(int frame, float* pose, const BoneMask* mask) {
    int count;
    int i;
    ReadFunction read;
    Layout* layout = mLayout;
    float* data = (float*)(layout + mNumLayoutWords + mNumLayoutWords) + frame * mFrameSize;
    Layout* end = layout + mNumLayoutWords;
    if (mask == 0) {
        while (layout < end) {
            count = (layout++)->mCount;
            for (i = 0; i < count; i++) {
                read = (layout++)->mRead;
                read(data, pose + 4);
            }
            pose += FLOATS_PER_BONE;
        }
    } else {
        int bone = 0;
        while (layout < end) {
            count = (layout++)->mCount;
            if (mask->IsBoneSet(bone)) {
                for (i = 0; i < count; i++) {
                    read = (layout++)->mRead;
                    read(data, pose + 4);
                }
            } else {
                for (i = 0; i < count; i++) {
                    read = (layout++)->mRead;
                    if (read == EulF3 || read == TranF3) {
                        data += 3;
                    } else if (read == QuatF4) {
                        data += 4;
                    }
                }
            }
            pose += FLOATS_PER_BONE;
            bone++;
        }
    }
}

// Tells the handlers about the events between the last playback time and this one. Playback that
// jumps back starts again from the event at the new place, and playback past the end of the track
// runs through to its last event first. A handler is found by the event's number.
void RawEventChannel::Eval(float previousTime, float time, int& index, float& lastTime,
                           EventHandler** handlers, void* data) {
    int numEvents = mNumEvents;
    const RawEvent* events = mEvents;
    int i;
    if (previousTime < lastTime) {
        for (i = index; i >= 0; i--) {
            if (events[i].mTime <= previousTime) {
                break;
            }
        }
        index = i + 1;
    }
    for (i = index; i < numEvents; i++) {
        if (events[i].mTime > previousTime) {
            break;
        }
    }
    index = i;
    if (previousTime == time) {
        if (index >= numEvents) {
            index = numEvents - 1;
        }
        for (i = index; i >= 0; i--) {
            if (events[i].mTime < time) {
                break;
            }
        }
        index = i + 1;
    } else if (time < previousTime) {
        for (i = index; i < numEvents; i++) {
            HandleEvents(time, handlers, data, events[i]);
        }
        index = 0;
    }
    for (i = index; i < numEvents; i++) {
        if (events[i].mTime <= time) {
            HandleEvents(time, handlers, data, events[i]);
        } else {
            break;
        }
    }
    index = i;
    if (index >= numEvents) {
        index = numEvents - 1;
    }
    lastTime = time;
}

// Unpacks a sound event's parameters and hands the event to its handler.
void CsisEventChannel::HandleEvents(float time, EventHandler** handlers, void* data,
                                    CsisEvent& event) {
    const CsisSounds* sounds = mSounds;
    RawEvent rawEvent;
    rawEvent.mId = sounds->mSounds[event.mSound].mEventId;
    rawEvent.mTime = event.mTime;
    rawEvent.mUnk08 = 0.0f;
    rawEvent.mUnk0C = 0.0f;
    CsisEventData eventData;
    int values[256];
    int numValues = sounds->mSounds[event.mSound].mNumValues;
    eventData.mUnk04 = sounds->mSounds[event.mSound].mUnk06;
    eventData.mData = data;
    eventData.mNumValues = numValues;
    eventData.mValues = values;
    const unsigned char* bits = mBits + mOffsets[event.mOffset];
    unsigned int shift = 0;
    for (int i = 0; i < numValues; i++) {
        int bitsLeft = sounds->GetBitCount(event.mSound, i);
        int valueShift = 0;
        int value = 0;
        do {
            int count = bitsLeft;
            if (count > (int)(8 - shift)) {
                count = 8 - shift;
            }
            value |= ((*bits >> shift) & ((1 << count) - 1)) << valueShift;
            bitsLeft -= count;
            shift += count;
            valueShift += count;
            if (shift > 7) {
                shift = 0;
                bits++;
            }
        } while (bitsLeft > 0);
        values[i] = sounds->GetLowest(event.mSound, i) + value;
    }
    EventHandler* handler = handlers[rawEvent.mId];
    if (handler) {
        handler->HandleEvent(time, &rawEvent, &eventData);
    }
}

// As RawEventChannel::Eval, for sound events.
void CsisEventChannel::Eval(float previousTime, float time, int& index, float& lastTime,
                            EventHandler** handlers, void* data) {
    int numEvents = mNumEvents;
    CsisEvent* events = mEvents;
    int i;
    if (previousTime < lastTime) {
        for (i = index; i >= 0; i--) {
            if (events[i].mTime <= previousTime) {
                break;
            }
        }
        index = i + 1;
    }
    for (i = index; i < numEvents; i++) {
        if (events[i].mTime > previousTime) {
            break;
        }
    }
    index = i;
    if (previousTime == time) {
        if (index >= numEvents) {
            index = numEvents - 1;
        }
        for (i = index; i >= 0; i--) {
            if (events[i].mTime < time) {
                break;
            }
        }
        index = i + 1;
    } else if (time < previousTime) {
        for (i = index; i < numEvents; i++) {
            HandleEvents(time, handlers, data, events[i]);
        }
        index = 0;
    }
    for (i = index; i < numEvents; i++) {
        if (events[i].mTime <= time) {
            HandleEvents(time, handlers, data, events[i]);
        } else {
            break;
        }
    }
    index = i;
    if (index >= numEvents) {
        index = numEvents - 1;
    }
    lastTime = time;
}

// The point of the stride at a time, blended from the packed angles around it. Past the last angle
// it goes on at the pace of the last two. A cycle starts over after its last frame. EA's mistake: a
// time below 0 comes out past the end of the cycle, as in FnCycle::WrapTime, so the runner's stride
// is read beyond the track's last angle.
void FnPhaseChan::Eval(float, float time, float* values) {
    const PhaseChannel* channel = (const PhaseChannel*)mMap;
    int lastFrame = channel->mNumFrames - 1;
    int cycles;
    if (channel->mFlags & 2) {
        if (time < 0.0f) {
            cycles = (int)(time / lastFrame);
            time = lastFrame - (time - cycles * lastFrame);
        } else if (time > lastFrame) {
            float over = time - lastFrame;
            cycles = (int)(over / lastFrame);
            time = over - cycles * lastFrame;
        }
    }
    int key = (int)time / mFramesPerAngle;
    float weight = (time - key * mFramesPerAngle) / mFramesPerAngle;
    float angle = channel->GetAngle(key);
    *values = angle; // Overwritten in both cases below.
    if (key < lastFrame / mFramesPerAngle + 1) {
        *values = (1.0f - weight) * angle + weight * channel->GetAngle(key + 1);
    } else {
        *values = (1.0f + weight) * angle - weight * channel->GetAngle(key - 1);
    }
}

// Brings a run of the channels from one frame to a later one by adding the packed steps in between.
// Going back, or without a frame to start from, it begins again with the first frame. The previous
// values can be in the same place as the new ones. EA's mistake in the 4-bit form: two channels
// share a byte, but the start is added as if each had its own, so a run that doesn't start at
// channel 0 gets other channels' steps. A run of one channel with an odd number gets none at all.
void DeltaCompressedData::DecompressValues(int start, int count, int from, int to,
                                           const float* previous, float* values) const {
    int i;
    const ChannelRange* range;
    unsigned char pair;
    if (to == from) {
        return;
    }
    const ChannelRange* allRanges = mRanges;
    const ChannelRange* ranges = allRanges + start;
    if (to < from || to == 0 || from == -1) {
        range = ranges;
        for (i = 0; i < count; i++) {
            values[i] = range->mFirst;
            range++;
        }
        from = 0;
    } else if (values != previous) {
        memcpy(values, previous, count * sizeof(float));
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16: {
        const unsigned short* step = (const unsigned short*)steps + from * mNumChannels + start;
        for (int frame = from; frame < to; frame++) {
            range = ranges;
            for (i = 0; i < count; i++) {
                values[i] += *step * range->mScale + range->mBase;
                step++;
                range++;
            }
        }
        break;
    }
    case 8: {
        const unsigned char* step = steps + from * mNumChannels + start;
        for (int frame = from; frame < to; frame++) {
            range = ranges;
            for (i = 0; i < count; i++) {
                values[i] += *step * range->mScale + range->mBase;
                step++;
                range++;
            }
        }
        break;
    }
    case 4: {
        const unsigned char* step = steps + from * ((mNumChannels + 1) / 2) + start;
        int last = count - 1;
        if (!(start & 1)) {
            for (int frame = from; frame < to; frame++) {
                range = ranges;
                i = 0;
                while (i < last) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                    range++;
                    i++;
                    values[i] += (pair >> 4) * range->mScale + range->mBase;
                    range++;
                    i++;
                }
                if (count & 1) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                }
            }
        } else {
            for (int frame = from; frame < to; frame++) {
                range = ranges;
                i = 0;
                if (i < last) {
                    pair = *step++;
                    values[i] += (pair >> 4) * range->mScale + range->mBase;
                    range++;
                    i++;
                }
                while (i < last) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                    range++;
                    i++;
                    values[i] += (pair >> 4) * range->mScale + range->mBase;
                    range++;
                    i++;
                }
                if (last & 1) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                }
            }
        }
        break;
    }
    }
}

// The same for all channels, with only a part of the last steps and with the values put where the
// index list says. Each entry of the list is for a group of channels. EA's mistake in the 4-bit
// form: low is true for the starts 0 and 1 only, where it should be true for every even start. The
// players always start at 0.
void DeltaCompressedData::DecompressValuesIndexed(int start, int count, int from, int to,
                                                  const float* previous, float* values,
                                                  int groupSize, unsigned short* indices,
                                                  float weight) const {
    int frame;
    int i;
    if (to == from) {
        return;
    }
    count /= groupSize;
    const ChannelRange* allRanges = mRanges;
    const ChannelRange* ranges = allRanges + start;
    if (to == 0 || from == -1 || to < from) {
        const ChannelRange* range = ranges;
        for (i = 0; i < count; i++) {
            unsigned short index = indices[i];
            for (int j = 0; j < groupSize; j++) {
                values[index + j] = range->mFirst;
                range++;
            }
        }
        from = 0;
    } else {
        int channel = 0;
        for (i = 0; i < count; i++) {
            unsigned short index = indices[i];
            for (int j = 0; j < groupSize; j++) {
                values[index + j] = previous[channel++];
            }
        }
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16: {
        const unsigned short* step = (const unsigned short*)steps + from * mNumChannels;
        for (frame = from; frame < to; frame++) {
            const ChannelRange* range = ranges;
            for (i = 0; i < count; i++) {
                unsigned short index = indices[i];
                for (int j = 0; j < groupSize; j++) {
                    values[index + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
    case 8: {
        const unsigned char* step = steps + from * mNumChannels;
        for (frame = from; frame < to; frame++) {
            const ChannelRange* range = ranges;
            for (i = 0; i < count; i++) {
                unsigned short index = indices[i];
                for (int j = 0; j < groupSize; j++) {
                    values[index + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
    case 4: {
        const unsigned char* step = steps + from * ((mNumChannels + 1) / 2);
        bool low = !(start & ~1);
        for (frame = from; frame < to; frame++) {
            const ChannelRange* range = ranges;
            for (i = 0; i < count; i++) {
                unsigned short index = indices[i];
                for (int j = 0; j < groupSize; j++) {
                    unsigned char value = *step;
                    if (low) {
                        value &= 15;
                    } else {
                        value >>= 4;
                        step++;
                    }
                    low = !low;
                    values[index + j] += (value * range->mScale + range->mBase) * weight;
                    range++;
                }
            }
            if (!low) {
                step++;
                low = true;
            }
        }
        break;
    }
    }
}

// DecompressValues for a selection of the groups. The other values stay as they are. There is no
// 4-bit form.
void DeltaCompressedData::DecompressValues(int groupSize, int from, int to, const float* previous,
                                           float* values, int numGroups,
                                           const unsigned short* groups) const {
    int i;
    int j;
    int channel;
    if (to == from) {
        return;
    }
    const ChannelRange* allRanges = mRanges;
    if (to < from || to == 0 || from == -1) {
        for (i = 0; i < numGroups; i++) {
            channel = groups[i] * groupSize;
            const ChannelRange* range = allRanges + channel;
            for (j = 0; j < groupSize; j++) {
                values[channel + j] = range->mFirst;
                range++;
            }
        }
        from = 0;
    } else if (values != previous) {
        for (i = 0; i < numGroups; i++) {
            channel = groups[i] * groupSize;
            for (j = 0; j < groupSize; j++) {
                values[channel + j] = previous[channel + j];
            }
        }
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                channel = groups[i] * groupSize;
                const unsigned short* step =
                    (const unsigned short*)steps + from * mNumChannels + channel;
                const ChannelRange* range = allRanges + channel;
                for (j = 0; j < groupSize; j++) {
                    values[channel + j] += *step * range->mScale + range->mBase;
                    step++;
                    range++;
                }
            }
        }
        break;
    case 8:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                channel = groups[i] * groupSize;
                const unsigned char* step = steps + from * mNumChannels + channel;
                const ChannelRange* range = allRanges + channel;
                for (j = 0; j < groupSize; j++) {
                    values[channel + j] += *step * range->mScale + range->mBase;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
}

// DecompressValuesIndexed for a selection of the groups. There is no 4-bit form.
void DeltaCompressedData::DecompressValuesIndexed(int from, int to, const float* previous,
                                                  float* values, int groupSize,
                                                  unsigned short* indices, float weight,
                                                  int numGroups,
                                                  const unsigned short* groups) const {
    int i;
    int j;
    int first; // The first of the group, in the track and then in the values.
    if (to == from) {
        return;
    }
    const ChannelRange* allRanges = mRanges;
    if (to == 0 || from == -1 || to < from) {
        for (i = 0; i < numGroups; i++) {
            const ChannelRange* range = allRanges + groups[i] * groupSize;
            first = indices[groups[i]];
            for (j = 0; j < groupSize; j++) {
                values[first + j] = range->mFirst;
                range++;
            }
        }
        from = 0;
    } else {
        for (i = 0; i < numGroups; i++) {
            first = indices[groups[i]];
            for (j = 0; j < groupSize; j++) {
                values[first + j] = previous[groups[i] * groupSize + j];
            }
        }
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                first = groups[i] * groupSize;
                const unsigned short* step =
                    (const unsigned short*)steps + from * mNumChannels + first;
                const ChannelRange* range = allRanges + first;
                first = indices[groups[i]];
                for (j = 0; j < groupSize; j++) {
                    values[first + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    case 8:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                first = groups[i] * groupSize;
                const unsigned char* step = steps + from * mNumChannels + first;
                const ChannelRange* range = allRanges + first;
                first = indices[groups[i]];
                for (j = 0; j < groupSize; j++) {
                    values[first + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
}

// Brings the sample buffer to a frame of the track, or to the nearest one it has.
inline void FnDeltaChan::DecompressFrame(int frame) {
    const DeltaPlaybackMap* map = (const DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numFrames = map->GetNumFrames();
    if (frame >= numFrames) {
        frame = numFrames - 1;
    } else if (frame < 0) {
        frame = 0;
    }
    data->DecompressValues(0, data->mNumChannels, mCachedFrame, frame, mSampleBuffer,
                           mSampleBuffer);
    mCachedFrame = frame;
}

// The same for the groups that the mask picks.
inline void FnDeltaChan::DecompressFrame(int groupSize, int frame) {
    const DeltaPlaybackMap* map = (const DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numFrames = map->GetNumFrames();
    if (frame >= numFrames) {
        frame = numFrames - 1;
    } else if (frame < 0) {
        frame = 0;
    }
    data->DecompressValues(groupSize, mCachedFrame, frame, mSampleBuffer, mSampleBuffer,
                           mIndexedBoneCount, mIndexedBones);
    mCachedFrame = frame;
}

// Puts the values at a time where the track says they go, blended between two frames when the time
// falls there.
void FnDeltaLerpChan::Eval(float, float time, float* values) {
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(frame);
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    int numFrames = map->GetNumFrames();
    unsigned short* places = map->mBoneOffsets;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (int i = 0; i < numChannels; i++) {
            values[places[i]] = mSampleBuffer[i];
        }
    } else {
        data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, values, 1,
                                      places, time - wholeFrames);
    }
}

// Does what Eval does, for a pose. With a mask it unpacks only the values of the mask's bones.
bool FnDeltaLerpChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        int frame = (int)time;
        int wholeFrames = frame;
        int nextFrame = frame + 1;
        DecompressFrame(frame);
        DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
        int numFrames = map->GetNumFrames();
        unsigned short* places = map->mBoneOffsets;
        const DeltaCompressedData* data = map->mData;
        int numChannels = data->mNumChannels;
        if (time == wholeFrames || nextFrame >= numFrames) {
            for (int i = 0; i < numChannels; i++) {
                pose[places[i]] = mSampleBuffer[i];
            }
        } else {
            data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, pose, 1,
                                          places, time - wholeFrames);
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The first call lists the values that belong to the mask's bones. EA's mistake: the list is never
// made again, not for another mask and not for another track, so a second mask still moves the
// bones of the first one.
bool FnDeltaLerpChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    unsigned short* places = map->mBoneOffsets;
    int numFrames = map->GetNumFrames();
    int numChannels = data->mNumChannels;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        for (i = 0; i < numChannels; i++) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(1, frame);
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            pose[places[index]] = mSampleBuffer[index];
        }
    } else {
        data->DecompressValuesIndexed(frame, nextFrame, mSampleBuffer, pose, 1, places,
                                      time - wholeFrames, mIndexedBoneCount, mIndexedBones);
    }
    return true;
}

// As FnDeltaLerpChan::Eval, for rotations: four values go to each place.
void FnDeltaQuatChan::Eval(float, float time, float* values) {
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(frame);
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    int numFrames = map->GetNumFrames();
    unsigned short* places = map->mBoneOffsets;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (int i = 0, group = 0; i < numChannels; i += 4, group++) {
            *(COORD4*)&values[places[group]] = *(COORD4*)&mSampleBuffer[i];
        }
    } else {
        data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, values, 4,
                                      places, time - wholeFrames);
    }
}

// Puts the rotations at a time into a pose, for all bones or for those of a mask.
bool FnDeltaQuatChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
        unsigned short* places = map->mBoneOffsets;
        const DeltaCompressedData* data = map->mData;
        int numFrames = map->GetNumFrames();
        int numChannels = data->mNumChannels;
        int frame = (int)time;
        int wholeFrames = frame;
        int nextFrame = frame + 1;
        DecompressFrame(frame);
        if (time == wholeFrames || nextFrame >= numFrames) {
            for (int i = 0, group = 0; i < numChannels; i += 4, group++) {
                *(COORD4*)&pose[places[group]] = *(COORD4*)&mSampleBuffer[i];
            }
        } else {
            data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, pose, 4,
                                          places, time - wholeFrames);
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The first call lists the rotations that belong to the mask's bones. The list stays the same for a
// second mask, as in FnDeltaLerpChan::EvalSQTMask.
bool FnDeltaQuatChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    unsigned short* places = map->mBoneOffsets;
    int numFrames = map->GetNumFrames();
    int numChannels = data->mNumChannels;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        int channel;
        for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(4, frame);
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            *(COORD4*)&pose[places[index]] = *(COORD4*)&mSampleBuffer[index * 4];
        }
    } else {
        data->DecompressValuesIndexed(frame, nextFrame, mSampleBuffer, pose, 4, places,
                                      time - wholeFrames, mIndexedBoneCount, mIndexedBones);
    }
    return true;
}

// The last key at or before a time. Key 0 is the start of the track, which the list leaves out: the
// frame of key 1 is the list's first. The search starts at the key of the last call.
inline int FnKeyDeltaChan::FindKey(float time) {
    const KeyDeltaMap* map = (const KeyDeltaMap*)mMap;
    int frame = (int)time;
    const unsigned short* frameNumbers = map->mFrameNumbers;
    int numKeys = map->GetNumFrames();
    if (time < frameNumbers[0]) {
        return 0;
    }
    int i;
    if (mCachedFrame <= 0) {
        i = 0;
    } else {
        i = mCachedFrame - 1;
    }
    if (frameNumbers[i] <= frame) {
        while (i < numKeys - 2 && frameNumbers[i + 1] <= frame) {
            i++;
        }
    } else {
        while (i > 0 && frameNumbers[i] > frame) {
            i--;
        }
    }
    return i + 1;
}

// Brings the sample buffer to the key at or before a time and returns its number.
inline int FnKeyDeltaChan::DecompressKey(float time) {
    int key = FindKey(time);
    const DeltaCompressedData* data = ((const KeyDeltaMap*)mMap)->mData;
    data->DecompressValues(0, data->mNumChannels, mCachedFrame, key, mSampleBuffer, mSampleBuffer);
    mCachedFrame = key;
    return key;
}

// The same for the groups that the mask picks.
inline int FnKeyDeltaChan::DecompressKey(int groupSize, float time) {
    int key = FindKey(time);
    const DeltaCompressedData* data = ((const KeyDeltaMap*)mMap)->mData;
    data->DecompressValues(groupSize, mCachedFrame, key, mSampleBuffer, mSampleBuffer,
                           mIndexedBoneCount, mIndexedBones);
    mCachedFrame = key;
    return key;
}

// Puts the values at a time into a pose, blended between the key before the time and the next one.
// Past the last key and before the start nothing is blended.
bool FnKeyLerpChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        int key = DecompressKey(time);
        KeyDeltaMap* map = (KeyDeltaMap*)mMap;
        const DeltaCompressedData* data = map->mData;
        int numChannels = data->mNumChannels;
        int numKeys = map->GetNumFrames();
        const unsigned short* frameNumbers = map->mFrameNumbers;
        unsigned short* places = map->mBoneOffsets;
        int keyFrame;
        if (key == 0) {
            keyFrame = 0;
        } else {
            keyFrame = frameNumbers[key - 1];
        }
        if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
            (key == 0 && time < 0.0f)) {
            for (int i = 0; i < numChannels; i++) {
                pose[places[i]] = mSampleBuffer[i];
            }
        } else {
            data->DecompressValuesIndexed(0, numChannels, key, key + 1, mSampleBuffer, pose, 1,
                                          places,
                                          (time - keyFrame) / (frameNumbers[key] - keyFrame));
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The same for the values that belong to the mask's bones. The first call lists them, and the list
// stays the same for a second mask, as in FnDeltaLerpChan::EvalSQTMask.
bool FnKeyLerpChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    KeyDeltaMap* map = (KeyDeltaMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    int numKeys = map->GetNumFrames();
    const unsigned short* frameNumbers = map->mFrameNumbers;
    unsigned short* places = map->mBoneOffsets;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        for (i = 0; i < numChannels; i++) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int key = DecompressKey(1, time);
    int keyFrame;
    if (key == 0) {
        keyFrame = 0;
    } else {
        keyFrame = frameNumbers[key - 1];
    }
    if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
        (key == 0 && time < 0.0f)) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            pose[places[index]] = mSampleBuffer[index];
        }
    } else {
        data->DecompressValuesIndexed(key, key + 1, mSampleBuffer, pose, 1, places,
                                      (time - keyFrame) / (frameNumbers[key] - keyFrame),
                                      mIndexedBoneCount, mIndexedBones);
    }
    return true;
}

// As FnKeyLerpChan::EvalSQT, for rotations. The next key's rotation is unpacked for each bone and
// the two are blended with QuatBlend.
bool FnKeyQuatChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    int i;
    int channel;
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        KeyDeltaMap* map = (KeyDeltaMap*)mMap;
        int numKeys = map->GetNumFrames();
        const DeltaCompressedData* data = map->mData;
        int numChannels = data->mNumChannels;
        const unsigned short* frameNumbers = map->mFrameNumbers;
        unsigned short* places = map->mBoneOffsets;
        int key = DecompressKey(time);
        int keyFrame;
        if (key == 0) {
            keyFrame = 0;
        } else {
            keyFrame = frameNumbers[key - 1];
        }
        if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
            (key == 0 && time < 0.0f)) {
            for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
                *(COORD4*)&pose[places[i]] = *(COORD4*)&mSampleBuffer[channel];
            }
        } else {
            float weight = (time - keyFrame) / (frameNumbers[key] - keyFrame);
            COORD4 next;
            for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
                data->DecompressValues(channel, 4, key, key + 1, &mSampleBuffer[channel],
                                       (float*)&next);
                COORD4* bone = (COORD4*)&pose[places[i]];
                QuatBlend(*(COORD4*)&mSampleBuffer[channel], next, weight, *bone);
            }
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The same for the rotations of the mask's bones. The first call lists them, and the list stays the
// same for a second mask, as in FnDeltaLerpChan::EvalSQTMask.
bool FnKeyQuatChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    KeyDeltaMap* map = (KeyDeltaMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    int numKeys = map->GetNumFrames();
    const unsigned short* frameNumbers = map->mFrameNumbers;
    unsigned short* places = map->mBoneOffsets;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        int channel;
        for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int key = DecompressKey(4, time);
    int keyFrame;
    if (key == 0) {
        keyFrame = 0;
    } else {
        keyFrame = frameNumbers[key - 1];
    }
    if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
        (key == 0 && time < 0.0f)) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            *(COORD4*)&pose[places[index]] = *(COORD4*)&mSampleBuffer[index * 4];
        }
    } else {
        float weight = (time - keyFrame) / (frameNumbers[key] - keyFrame);
        COORD4 next;
        for (i = 0; i < mIndexedBoneCount; i++) {
            data->DecompressValues(mIndexedBones[i] * 4, 4, key, key + 1,
                                   &mSampleBuffer[mIndexedBones[i] * 4], (float*)&next);
            COORD4* bone = (COORD4*)&pose[places[mIndexedBones[i]]];
            QuatBlend(*(COORD4*)&mSampleBuffer[mIndexedBones[i] * 4], next, weight,
                      *bone);
        }
    }
    return true;
}

// The next address that a float can have.
static inline const void* Align4(const void* data) {
    return (const void*)(((int)data + 3) & ~3);
}

// Reads three packed values and moves on to the next three.
static inline void UnpackF3(const StatelessF3::Range& range, const short*& sample, COORD3& value) {
    value.x = range.mScale[0] * sample[0];
    value.y = range.mScale[1] * sample[1];
    value.z = range.mScale[2] * sample[2];
    sample += 3;
}

// Puts the positions at a time into a pose, between two of the stored frames when the time falls
// there. A track without frame numbers has every frame.
bool FnStatelessF3::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mUseFPS) {
        time *= mFramesPerSecond;
    }
    int frame = (int)time;
    int wholeFrames = frame;
    const StatelessF3* channel = (const StatelessF3*)mMap;
    int key;
    bool interpolate;
    float weight = 0.0f;
    if (channel->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= channel->mNumFrames) {
            key = channel->mNumFrames - 1;
        } else {
            key = frame;
        }
        interpolate = time != wholeFrames;
        weight = time - wholeFrames;
        if (key >= channel->mNumFrames - 1) {
            interpolate = false;
        }
    } else {
        if (frame < channel->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last = mKeyIndex > 0 ? mKeyIndex - 1 : 0;
            if (channel->mFrameNumbers[last] <= frame) {
                while (last < channel->mNumFrames - 2 &&
                       channel->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && channel->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
        if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)channel->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)channel->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)channel->mFrameNumbers[key] - keyTime);
            }
        }
        if (key >= channel->mNumFrames - 1) {
            interpolate = false;
        }
    }
    mKeyIndex = key;
    if (mask == 0) {
        int numComponents = channel->mNumComponents;
        const StatelessF3::Range* ranges = channel->mRanges;
        const unsigned short* offsets = channel->mComponentOffsets;
        const short* samples = (const short*)(ranges + numComponents);
        const short* sample = samples + key * 3 * numComponents;
        int i;
        if (interpolate) {
            const short* nextSample = samples + (key + 1) * 3 * numComponents;
            for (i = 0; i < numComponents; i++) {
                COORD3 from;
                COORD3 to;
                UnpackF3(ranges[i], sample, from);
                UnpackF3(ranges[i], nextSample, to);
                int offset = offsets[i];
                pose[offset] = weight * (to.x - from.x) + from.x;
                pose[offset + 1] = weight * (to.y - from.y) + from.y;
                pose[offset + 2] = weight * (to.z - from.z) + from.z;
            }
        } else {
            for (i = 0; i < numComponents; i++) {
                int offset = offsets[i];
                const float* scale = ranges[i].mScale;
                pose[offset] = scale[0] * sample[0];
                pose[offset + 1] = scale[1] * sample[1];
                pose[offset + 2] = scale[2] * sample[2];
                sample += 3;
            }
        }
        if (channel->mNumConstComponents != 0) {
            const COORD3* values = (const COORD3*)Align4(
                samples + channel->mNumFrames * 3 * channel->mNumComponents);
            const unsigned short* constOffsets =
                channel->mComponentOffsets + channel->mNumComponents;
            for (i = 0; i < channel->mNumConstComponents; i++) {
                int offset = constOffsets[i];
                pose[offset] = values[i].x;
                pose[offset + 1] = values[i].y;
                pose[offset + 2] = values[i].z;
            }
        }
    } else {
        return EvalSQTMask(time, pose, mask, interpolate, key, weight);
    }
    return true;
}

// The same for the bones of a mask, with the key and the weight already found. The stored positions
// are only passed over for bones in the mask, so the ones after a bone outside it shift. The bones
// that keep one position are tested with the numbers of the first moving bones.
bool FnStatelessF3::EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate,
                                int key, float weight) {
    int i;
    int offset;
    // Nothing else reads mCachedMask: every frame is whole, so a new mask needs no new start.
    if (mask != mCachedMask) {
        mCachedMask = mask;
    }
    const StatelessF3* channel = (const StatelessF3*)mMap;
    int numComponents = channel->mNumComponents;
    const StatelessF3::Range* ranges = channel->mRanges;
    const unsigned short* offsets = channel->mComponentOffsets;
    const short* samples = (const short*)(ranges + numComponents);
    const short* sample = samples + key * 3 * numComponents;
    unsigned char bones[120];
    int j = 0;
    if (numComponents != 0) {
        do {
            bones[j] = offsets[j] / FLOATS_PER_BONE;
            j++;
        } while (j < channel->mNumComponents);
    }
    if (interpolate) {
        const short* nextSample = samples + (key + 1) * 3 * channel->mNumComponents;
        for (i = 0; i < numComponents; i++) {
            if (mask->IsBoneSet(bones[i])) {
                COORD3 from;
                COORD3 to;
                UnpackF3(ranges[i], sample, from);
                UnpackF3(ranges[i], nextSample, to);
                offset = offsets[i];
                pose[offset] = weight * (to.x - from.x) + from.x;
                pose[offset + 1] = weight * (to.y - from.y) + from.y;
                pose[offset + 2] = weight * (to.z - from.z) + from.z;
            }
        }
    } else {
        for (i = 0; i < numComponents; i++) {
            if (mask->IsBoneSet(bones[i])) {
                offset = offsets[i];
                const float* scale = ranges[i].mScale;
                pose[offset] = scale[0] * sample[0];
                pose[offset + 1] = scale[1] * sample[1];
                pose[offset + 2] = scale[2] * sample[2];
                sample += 3;
            }
        }
    }
    if (channel->mNumConstComponents != 0) {
        const COORD3* values = (const COORD3*)Align4(
            samples + channel->mNumFrames * 3 * channel->mNumComponents);
        const unsigned short* constOffsets = channel->mComponentOffsets + channel->mNumComponents;
        for (i = 0; i < channel->mNumConstComponents; i++) {
            if (mask->IsBoneSet(bones[i])) {
                offset = constOffsets[i];
                pose[offset] = values[i].x;
                pose[offset + 1] = values[i].y;
                pose[offset + 2] = values[i].z;
            }
        }
    }
    return true;
}

// EvalSQT with the key and the weight that the rotation track already found.
bool FnStatelessF3::EvalSQTfast(float time, float* pose, const BoneMask* mask, bool interpolate,
                                int key, float weight) {
    mKeyIndex = key;
    if (mask == 0) {
        const StatelessF3* channel = (const StatelessF3*)mMap;
        int numComponents = channel->mNumComponents;
        const StatelessF3::Range* ranges = channel->mRanges;
        const unsigned short* offsets = channel->mComponentOffsets;
        const short* samples = (const short*)(ranges + numComponents);
        const short* sample = samples + key * 3 * numComponents;
        int i;
        if (interpolate) {
            const short* nextSample = samples + (key + 1) * 3 * numComponents;
            for (i = 0; i < numComponents; i++) {
                COORD3 from;
                COORD3 to;
                UnpackF3(ranges[i], sample, from);
                UnpackF3(ranges[i], nextSample, to);
                int offset = offsets[i];
                pose[offset] = weight * (to.x - from.x) + from.x;
                pose[offset + 1] = weight * (to.y - from.y) + from.y;
                pose[offset + 2] = weight * (to.z - from.z) + from.z;
            }
        } else {
            for (i = 0; i < numComponents; i++) {
                int offset = offsets[i];
                const float* scale = ranges[i].mScale;
                pose[offset] = scale[0] * sample[0];
                pose[offset + 1] = scale[1] * sample[1];
                pose[offset + 2] = scale[2] * sample[2];
                sample += 3;
            }
        }
        if (channel->mNumConstComponents != 0) {
            const COORD3* values = (const COORD3*)Align4(
                samples + channel->mNumFrames * 3 * channel->mNumComponents);
            const unsigned short* constOffsets =
                channel->mComponentOffsets + channel->mNumComponents;
            for (i = 0; i < channel->mNumConstComponents; i++) {
                int offset = constOffsets[i];
                pose[offset] = values[i].x;
                pose[offset + 1] = values[i].y;
                pose[offset + 2] = values[i].z;
            }
        }
    } else {
        return EvalSQTMask(time, pose, mask, interpolate, key, weight);
    }
    return true;
}

// Rotations are stored in half words: a float without its lowest 15 bits and the top bit of its
// exponent, which is 0 for values below 2.
static inline void ExpandHalf(unsigned short half, float* value) {
    *(unsigned int*)value = ((half & 0x8000) << 16) | ((half & 0x7FFF) << 15);
}

// Puts the rotations at a time into a pose, as FnStatelessF3::EvalSQT does for positions, and then
// the positions of the track that goes with them. The blended rotations are not normalized.
bool FnStatelessQ::EvalSQT(float time, float* pose, const BoneMask* mask) {
    int i;
    int index;
    if (mUseFPS) {
        time *= mFramesPerSecond;
    }
    int frame = (int)time;
    int wholeFrames = frame;
    const StatelessQ* channel = (const StatelessQ*)mMap;
    int key;
    bool interpolate;
    float weight = 0.0f;
    if (channel->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= channel->mNumFrames) {
            key = channel->mNumFrames - 1;
        } else {
            key = frame;
        }
        interpolate = time != wholeFrames;
        weight = time - wholeFrames;
        if (key >= channel->mNumFrames - 1) {
            interpolate = false;
        }
    } else {
        if (frame < channel->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last = mKeyIndex > 0 ? mKeyIndex - 1 : 0;
            if (channel->mFrameNumbers[last] <= frame) {
                while (last < channel->mNumFrames - 2 &&
                       channel->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && channel->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
        if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)channel->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)channel->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)channel->mFrameNumbers[key] - keyTime);
            }
        }
        if (key >= channel->mNumFrames - 1) {
            interpolate = false;
        }
    }
    mKeyIndex = key;
    if (mask == 0) {
        // Nothing else reads mCachedMask.
        if (mCachedMask != 0) {
            mCachedMask = 0;
        }
        int numBones = channel->mNumBones;
        const unsigned short* rotations = channel->mRotations;
        const unsigned short* rotation = rotations + key * 4 * numBones;
        float* values = pose + 4;
        const unsigned char* bones = channel->mBoneIndices;
        if (interpolate && key < channel->mNumFrames - 1) {
            const unsigned short* nextRotation = rotations + (key + 1) * 4 * numBones;
            for (i = 0; i < numBones; i++) {
                COORD4 from;
                COORD4 to;
                ExpandHalf(*rotation++, &from.x);
                ExpandHalf(*rotation++, &from.y);
                ExpandHalf(*rotation++, &from.z);
                ExpandHalf(*rotation++, &from.w);
                ExpandHalf(*nextRotation++, &to.x);
                ExpandHalf(*nextRotation++, &to.y);
                ExpandHalf(*nextRotation++, &to.z);
                ExpandHalf(*nextRotation++, &to.w);
                index = bones[i] * FLOATS_PER_BONE;
                values[index] = weight * (to.x - from.x) + from.x;
                values[index + 1] = weight * (to.y - from.y) + from.y;
                values[index + 2] = weight * (to.z - from.z) + from.z;
                values[index + 3] = weight * (to.w - from.w) + from.w;
            }
        } else {
            for (i = 0; i < numBones; i++) {
                index = bones[i] * FLOATS_PER_BONE;
                ExpandHalf(*rotation++, &values[index++]);
                ExpandHalf(*rotation++, &values[index++]);
                ExpandHalf(*rotation++, &values[index++]);
                ExpandHalf(*rotation++, &values[index]);
            }
        }
        int numConstBones = channel->mNumConstBones;
        if (numConstBones > 0) {
            const unsigned short* constRotation =
                rotations + channel->mNumFrames * 4 * channel->mNumBones;
            const unsigned char* constBones = channel->mBoneIndices + channel->mNumBones;
            for (i = 0; i < numConstBones; i++) {
                index = constBones[i] * FLOATS_PER_BONE;
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index]);
            }
        }
    } else {
        EvalSQTMask(time, pose, mask, interpolate, key, weight);
    }
    if (channel->mPositionTrack != 0) {
        channel->mPositionTrack->EvalSQTfast(time, pose, mask, interpolate, key, weight);
    }
    return true;
}

// The rotations for the bones of a mask. The stored rotations of the bones that do not move are
// only passed over for bones in the mask.
bool FnStatelessQ::EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate,
                               int key, float weight) {
    int i;
    int index;
    const unsigned short* from16;
    const unsigned short* to16;
    // Nothing else reads mCachedMask: every frame is whole, so a new mask needs no new start.
    if (mask != mCachedMask) {
        mCachedMask = mask;
    }
    const StatelessQ* channel = (const StatelessQ*)mMap;
    int numBones = channel->mNumBones;
    const unsigned char* bones = channel->mBoneIndices;
    const unsigned short* rotations = channel->mRotations;
    const unsigned short* rotation = rotations + key * 4 * numBones;
    float* values = pose + 4;
    if (interpolate && key < channel->mNumFrames - 1) {
        const unsigned short* nextRotation = rotations + (key + 1) * 4 * numBones;
        for (i = 0; i < numBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                from16 = rotation + i * 4;
                to16 = nextRotation + i * 4;
                COORD4 from;
                COORD4 to;
                ExpandHalf(*from16++, &from.x);
                ExpandHalf(*from16++, &from.y);
                ExpandHalf(*from16++, &from.z);
                ExpandHalf(*from16++, &from.w);
                ExpandHalf(*to16++, &to.x);
                ExpandHalf(*to16++, &to.y);
                ExpandHalf(*to16++, &to.z);
                ExpandHalf(*to16++, &to.w);
                index = bones[i] * FLOATS_PER_BONE;
                values[index] = weight * (to.x - from.x) + from.x;
                values[index + 1] = weight * (to.y - from.y) + from.y;
                values[index + 2] = weight * (to.z - from.z) + from.z;
                values[index + 3] = weight * (to.w - from.w) + from.w;
            }
        }
    } else {
        for (i = 0; i < numBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                from16 = rotation + i * 4;
                index = bones[i] * FLOATS_PER_BONE;
                ExpandHalf(*from16++, &values[index++]);
                ExpandHalf(*from16++, &values[index++]);
                ExpandHalf(*from16++, &values[index++]);
                ExpandHalf(*from16++, &values[index]);
            }
        }
    }
    int numConstBones = channel->mNumConstBones;
    if (numConstBones > 0) {
        const unsigned short* constRotation =
            rotations + channel->mNumFrames * 4 * channel->mNumBones;
        const unsigned char* constBones = channel->mBoneIndices + channel->mNumBones;
        for (i = 0; i < numConstBones; i++) {
            if (mask->IsBoneSet(constBones[i])) {
                index = constBones[i] * FLOATS_PER_BONE;
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index]);
            }
        }
    }
    return true;
}

// Mixes two rotations part by part, without the way round or the length.
static inline void Lerp(const COORD4& from, const COORD4& to, float weight, COORD4& result) {
    result.x = weight * (to.x - from.x) + from.x;
    result.y = weight * (to.y - from.y) + from.y;
    result.z = weight * (to.z - from.z) + from.z;
    result.w = weight * (to.w - from.w) + from.w;
}

// Takes the rotations of a bin from its frame first to its frame last, one step for each frame.
inline void FnDeltaQFast::AddDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                   int last, COORD4* rotations) {
    DeltaQFastDelta* delta = (DeltaQFastDelta*)(physical + map->mNumBones) + first * map->mNumBones;
    for (int frame = first; frame < last; frame++) {
        for (int i = 0; i < map->mNumBones; i++) {
            COORD4 step;
            delta->Unpack(mScales[i], step);
            rotations[i].x += step.x;
            rotations[i].y += step.y;
            rotations[i].z += step.z;
            rotations[i].w += step.w;
            delta++;
        }
    }
}

// The same backwards, from a later frame to an earlier one.
inline void FnDeltaQFast::SubDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                   int last, COORD4* rotations) {
    DeltaQFastDelta* delta =
        (DeltaQFastDelta*)(physical + map->mNumBones) + (first * map->mNumBones - 1);
    for (int frame = first - 1; frame >= last; frame--) {
        for (int i = map->mNumBones - 1; i >= 0; i--) {
            COORD4 step;
            delta->Unpack(mScales[i], step);
            rotations[i].x -= step.x;
            rotations[i].y -= step.y;
            rotations[i].z -= step.z;
            rotations[i].w -= step.w;
            delta--;
        }
    }
}

// Finds the parts of the new map and makes room for the bones' scales and two sets of rotations.
// A player that already had a map would lose its earlier allocation.
void FnDeltaQFast::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    DeltaQFast* channel = (DeltaQFast*)map;
    DeltaQFastRange* ranges = channel->mRanges;
    mBins = (unsigned char*)&ranges[channel->mNumBones];
    mConstBones = channel->GetConstBoneIdx();
    mConstRotations = channel->GetConstPhysical();
    mBinSize = channel->GetBinSize();
    if (channel->mNumBones != 0) {
        int rangesSize = channel->mNumBones * sizeof(DeltaQFastScale);
        int samplesSize = channel->mNumBones * sizeof(COORD4);
        char* block = (char*)gMemoryPoolManager->NewBlockAux(samplesSize * 2 + rangesSize);
        mScales = (DeltaQFastScale*)block;
        mUnk20 = (COORD4*)(block + rangesSize);
        mRotations = mUnk20;
        mUnk2C = (COORD4*)(block + rangesSize + samplesSize);
        mNextRotations = mUnk2C;
        for (int i = 0; i < channel->mNumBones; i++) {
            ranges[i].Unpack(mScales[i]);
        }
    }
}

// The numbers of the bones that do not move. They follow the last bin, which can be short.
inline unsigned char* DeltaQFast::GetConstBoneIdx() {
    int numBins = mNumFrames / (unsigned int)GetBinLength();
    DeltaQFastRange* ranges = mRanges;
    unsigned char* data = (unsigned char*)&ranges[mNumBones] + GetBinSize() * numBins;
    int rest = mNumFrames - numBins * GetBinLength();
    if (rest > 0) {
        data += GetFramesSize(rest);
    }
    return data;
}

// Their rotations, from the next even address.
inline DeltaQFastPhysical* DeltaQFast::GetConstPhysical() {
    return (DeltaQFastPhysical*)(((int)GetConstBoneIdx() + mNumConstBones + 1) & ~1);
}

// Puts the rotations at a time into a pose. The player keeps the rotations of the last key and
// reaches a key nearby by single steps; another bin starts from its whole rotations.
bool FnDeltaQFast::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mNextKey = mKey = -1;
        }
        DeltaQFast* map = (DeltaQFast*)mMap;
        COORD4* rotations = (COORD4*)(pose + 4);
        const unsigned char* bones = map->mBones;
        if (map->mNumBones != 0) {
            int frame = (int)time;
            int wholeFrames = frame;
            int key;
            if (map->mFrameNumbers == 0) {
                if (frame < 0) {
                    key = 0;
                } else if (frame >= map->mNumFrames) {
                    key = map->mNumFrames - 1;
                } else {
                    key = frame;
                }
            } else {
                if (frame < map->mFrameNumbers[0]) {
                    key = 0;
                } else {
                    int last;
                    if (mKey <= 0) {
                        last = 0;
                    } else {
                        last = mKey - 1;
                    }
                    if (map->mFrameNumbers[last] <= frame) {
                        while (last < map->mNumFrames - 2 &&
                               map->mFrameNumbers[last + 1] <= frame) {
                            last++;
                        }
                    } else {
                        while (last > 0 && map->mFrameNumbers[last] > frame) {
                            last--;
                        }
                    }
                    key = last + 1;
                }
            }
            int cachedBin = mKey >> map->mBinShift;
            int bin = key >> map->mBinShift;
            int binMask = map->GetBinMask();
            int binFrame = key & binMask;
            int nextKey = key + 1;
            if (mNextKey == key) {
                COORD4* next = mNextRotations;
                COORD4* current = mRotations;
                mRotations = next;
                mNextRotations = current;
                mNextKey = mKey;
            } else {
                if (mKey == nextKey) {
                    for (int i = 0; i < map->mNumBones; i++) {
                        mNextRotations[i] = mRotations[i];
                    }
                    mNextKey = mKey;
                }
                DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + bin * mBinSize);
                bool restart = key < mKey && !gStepsBack;
                int cachedBinFrame;
                if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
                    for (int i = 0; i < map->mNumBones; i++) {
                        physical[i].Unpack(mRotations[i]);
                    }
                    cachedBinFrame = 0;
                } else if (key < mKey) {
                    // Backwards and forwards start from the same frame.
                    cachedBinFrame = mKey & binMask;
                } else {
                    cachedBinFrame = mKey & binMask;
                }
                if (cachedBinFrame < binFrame) {
                    AddDelta(physical, map, cachedBinFrame, binFrame, mRotations);
                } else if (cachedBinFrame > binFrame) {
                    SubDelta(physical, map, cachedBinFrame, binFrame, mRotations);
                }
            }
            mKey = key;
            bool interpolate;
            float weight;
            if (map->mFrameNumbers == 0) {
                interpolate = time != wholeFrames;
                if (interpolate) {
                    weight = time - wholeFrames;
                }
            } else if (key == 0) {
                interpolate = time != 0.0f;
                if (interpolate) {
                    weight = time / (float)map->mFrameNumbers[0];
                }
            } else {
                float keyTime = (float)map->mFrameNumbers[key - 1];
                interpolate = time != keyTime;
                if (interpolate) {
                    weight = (time - keyTime) /
                             ((float)map->mFrameNumbers[key] - keyTime);
                }
            }
            if (interpolate && key < map->mNumFrames - 1) {
                UpdateNextQs(map, nextKey, bin, binFrame);
                for (int i = 0; i < map->mNumBones; i++) {
                    Lerp(mRotations[i], mNextRotations[i], weight, rotations[bones[i] * 3]);
                }
            } else {
                for (int i = 0; i < map->mNumBones; i++) {
                    rotations[bones[i] * 3] = mRotations[i];
                }
            }
        }
        if (map->mNumConstBones != 0) {
            for (int i = 0; i < map->mNumConstBones; i++) {
                mConstRotations[i].Unpack(rotations[mConstBones[i] * 3]);
            }
        }
        return true;
    }
    return EvalSQTMask(time, pose, mask);
}

// Makes the rotations of the key after the current one: a step on, or the start of the next bin.
void FnDeltaQFast::UpdateNextQs(DeltaQFast* map, int key, int bin, int binFrame) {
    if (key != mNextKey) {
        int nextBin = key >> map->mBinShift;
        DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                physical[i].Unpack(mNextRotations[i]);
            }
        } else {
            DeltaQFastDelta* delta =
                (DeltaQFastDelta*)(physical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                delta->Unpack(mScales[i], step);
                mNextRotations[i].x = step.x + mRotations[i].x;
                mNextRotations[i].y = step.y + mRotations[i].y;
                mNextRotations[i].z = step.z + mRotations[i].z;
                mNextRotations[i].w = step.w + mRotations[i].w;
                delta++;
            }
        }
        mNextKey = key;
    }
}

// The same as EvalSQT for the bones of a mask.
bool FnDeltaQFast::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mNextKey = mKey = -1;
    }
    DeltaQFast* map = (DeltaQFast*)mMap;
    COORD4* rotations = (COORD4*)(pose + 4);
    const unsigned char* bones = map->mBones;
    if (map->mNumBones != 0) {
        int frame = (int)time;
        int wholeFrames = frame;
        int key;
        if (map->mFrameNumbers == 0) {
            if (frame < 0) {
                key = 0;
            } else if (frame >= map->mNumFrames) {
                key = map->mNumFrames - 1;
            } else {
                key = frame;
            }
        } else {
            if (frame < map->mFrameNumbers[0]) {
                key = 0;
            } else {
                int last;
                if (mKey <= 0) {
                    last = 0;
                } else {
                    last = mKey - 1;
                }
                if (map->mFrameNumbers[last] <= frame) {
                    while (last < map->mNumFrames - 2 && map->mFrameNumbers[last + 1] <= frame) {
                        last++;
                    }
                } else {
                    while (last > 0 && map->mFrameNumbers[last] > frame) {
                        last--;
                    }
                }
                key = last + 1;
            }
        }
        int cachedBin = mKey >> map->mBinShift;
        int bin = key >> map->mBinShift;
        int binMask = map->GetBinMask();
        int binFrame = key & binMask;
        int nextKey = key + 1;
        if (mNextKey == key) {
            COORD4* next = mNextRotations;
            COORD4* current = mRotations;
            mRotations = next;
            mNextRotations = current;
            mNextKey = mKey;
        } else {
            if (mKey == nextKey) {
                for (int i = 0; i < map->mNumBones; i++) {
                    mNextRotations[i] = mRotations[i];
                }
                mNextKey = mKey;
            }
            DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + bin * mBinSize);
            bool restart = key < mKey && !gStepsBack;
            int cachedBinFrame;
            if (mKey == -1 || bin != cachedBin || restart) {
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        physical[i].Unpack(mRotations[i]);
                    }
                }
                cachedBinFrame = 0;
            } else if (key < mKey) {
                // Backwards and forwards start from the same frame.
                cachedBinFrame = mKey & binMask;
            } else {
                cachedBinFrame = mKey & binMask;
            }
            if (cachedBinFrame < binFrame) {
                AddDeltaMask(physical, map, cachedBinFrame, binFrame, mRotations, mask);
            } else if (cachedBinFrame > binFrame) {
                SubDeltaMask(physical, map, cachedBinFrame, binFrame, mRotations, mask);
            }
        }
        mKey = key;
        bool interpolate;
        float weight;
        if (map->mFrameNumbers == 0) {
            interpolate = time != wholeFrames;
            if (interpolate) {
                weight = time - wholeFrames;
            }
        } else if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)map->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)map->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight =
                    (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
            }
        }
        if (interpolate && key < map->mNumFrames - 1) {
            UpdateNextQsMask(map, nextKey, bin, binFrame, mask);
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    Lerp(mRotations[i], mNextRotations[i], weight, rotations[bones[i] * 3]);
                }
            }
        } else {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    rotations[bones[i] * 3] = mRotations[i];
                }
            }
        }
    }
    if (map->mNumConstBones != 0) {
        for (int i = 0; i < map->mNumConstBones; i++) {
            if (mask->IsBoneSet(mConstBones[i])) {
                mConstRotations[i].Unpack(rotations[mConstBones[i] * 3]);
            }
        }
    }
    return true;
}

// AddDelta for the bones of a mask.
void FnDeltaQFast::AddDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                int last, COORD4* rotations, const BoneMask* mask) {
    const unsigned char* bones = map->mBones;
    DeltaQFastDelta* delta = (DeltaQFastDelta*)(physical + map->mNumBones) + first * map->mNumBones;
    for (int frame = first; frame < last; frame++) {
        for (int i = 0; i < map->mNumBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                COORD4 step;
                delta->Unpack(mScales[i], step);
                rotations[i].x += step.x;
                rotations[i].y += step.y;
                rotations[i].z += step.z;
                rotations[i].w += step.w;
            }
            delta++;
        }
    }
}

// SubDelta for the bones of a mask.
void FnDeltaQFast::SubDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                int last, COORD4* rotations, const BoneMask* mask) {
    const unsigned char* bones = map->mBones;
    DeltaQFastDelta* delta =
        (DeltaQFastDelta*)(physical + map->mNumBones) + (first * map->mNumBones - 1);
    for (int frame = first - 1; frame >= last; frame--) {
        for (int i = map->mNumBones - 1; i >= 0; i--) {
            if (mask->IsBoneSet(bones[i])) {
                COORD4 step;
                delta->Unpack(mScales[i], step);
                rotations[i].x -= step.x;
                rotations[i].y -= step.y;
                rotations[i].z -= step.z;
                rotations[i].w -= step.w;
            }
            delta--;
        }
    }
}

// UpdateNextQs for the bones of a mask.
void FnDeltaQFast::UpdateNextQsMask(DeltaQFast* map, int key, int bin, int binFrame,
                                    const BoneMask* mask) {
    if (key != mNextKey) {
        int nextBin = key >> map->mBinShift;
        const unsigned char* bones = map->mBones;
        DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    physical[i].Unpack(mNextRotations[i]);
                }
            }
        } else {
            DeltaQFastDelta* delta =
                (DeltaQFastDelta*)(physical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    delta->Unpack(mScales[i], step);
                    mNextRotations[i].x = step.x + mRotations[i].x;
                    mNextRotations[i].y = step.y + mRotations[i].y;
                    mNextRotations[i].z = step.z + mRotations[i].z;
                    mNextRotations[i].w = step.w + mRotations[i].w;
                }
                delta++;
            }
        }
        mNextKey = key;
    }
}

// Mixes two values.
static inline float Lerp(float from, float to, float weight) {
    return (to - from) * weight + from;
}

// The room that the masked calls of FnDeltaF3 and FnDeltaF1 have for the bones of their tracks.
// They don't check that a map stays below it.
enum { MAX_MASKED_TRACKS = 80 };

// Puts the positions at a time into a pose, in the way of FnDeltaQFast::EvalSQT.
bool FnDeltaF3::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mCurrentSamples == 0) {
        InitBuffersAsRequired();
    }
    if (mask != 0) {
        return EvalSQTMask(time, pose, mask);
    }
    if (mCachedMask != 0) {
        mCachedMask = 0;
        mNextKey = mKey = -1;
    }
    const DeltaF3* map = (const DeltaF3*)mMap;
    int frame = (int)time;
    int wholeFrames = frame;
    int key;
    if (map->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= map->mNumFrames) {
            key = map->mNumFrames - 1;
        } else {
            key = frame;
        }
    } else {
        if (frame < map->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last;
            if (mKey <= 0) {
                last = 0;
            } else {
                last = mKey - 1;
            }
            if (map->mFrameNumbers[last] <= frame) {
                while (last < map->mNumFrames - 2 && map->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && map->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
    }
    int binShift = map->mBinShift;
    int deltaSize = map->GetDeltaSize();
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const DeltaF3Physical* physical = map->GetBin(bin);
    COORD4 step;
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        COORD4* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            mDecodeTable[i].Unpack(physical[i], mCurrentSamples[i]);
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    const DeltaF3Delta* delta;
    int f;
    if (cachedBinFrame < binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame);
        for (f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mDecodeTable[i].UnpackStep(delta[i], step);
                mCurrentSamples[i].x += step.x;
                mCurrentSamples[i].y += step.y;
                mCurrentSamples[i].z += step.z;
            }
            delta = (const DeltaF3Delta*)((const char*)delta + deltaSize);
        }
    } else if (cachedBinFrame > binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mDecodeTable[i].UnpackStep(delta[i], step);
                mCurrentSamples[i].x -= step.x;
                mCurrentSamples[i].y -= step.y;
                mCurrentSamples[i].z -= step.z;
            }
            delta = (const DeltaF3Delta*)((const char*)delta - deltaSize);
        }
    }
    mKey = key;
    bool interpolate;
    float weight = 1.0f;
    if (map->mFrameNumbers == 0) {
        interpolate = time != wholeFrames;
        if (interpolate) {
            weight = time - wholeFrames;
        }
    } else if (key == 0) {
        interpolate = time != 0.0f;
        if (interpolate) {
            weight = time / (float)map->mFrameNumbers[0];
        }
    } else {
        float keyTime = (float)map->mFrameNumbers[key - 1];
        interpolate = time != keyTime;
        if (interpolate) {
            weight = (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    const unsigned short* offsets = map->mBoneOffsets;
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        physical = map->GetBin(nextBin);
        const DeltaF3Physical* next = physical;
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, next++, i++) {
                    mDecodeTable[i].Unpack(*next, mNextSamples[i]);
                    pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                    pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                    pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                }
            } else {
                delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    COORD4 step;
                    COORD4 unused; // Nothing uses it.
                    mDecodeTable[i].UnpackStep(delta[i], step);
                    mNextSamples[i].x = mCurrentSamples[i].x + step.x;
                    mNextSamples[i].y = mCurrentSamples[i].y + step.y;
                    mNextSamples[i].z = mCurrentSamples[i].z + step.z;
                    pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                    pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                    pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                }
            }
            mNextKey = nextKey;
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            *(COORD3*)&pose[offsets[i]] = *(COORD3*)&mCurrentSamples[i];
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            int offset = *place++;
            pose[offset++] = *constValues++;
            pose[offset++] = *constValues++;
            pose[offset] = *constValues++;
        }
    }
    return true;
}

// The same as EvalSQT for the bones of a mask.
bool FnDeltaF3::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mNextKey = mKey = -1;
    }
    const DeltaF3* map = (const DeltaF3*)mMap;
    int frame = (int)time;
    int wholeFrames = frame;
    int key;
    if (map->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= map->mNumFrames) {
            key = map->mNumFrames - 1;
        } else {
            key = frame;
        }
    } else {
        if (frame < map->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last;
            if (mKey <= 0) {
                last = 0;
            } else {
                last = mKey - 1;
            }
            if (map->mFrameNumbers[last] <= frame) {
                while (last < map->mNumFrames - 2 && map->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && map->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
    }
    int binShift = map->mBinShift;
    int deltaSize = map->GetDeltaSize();
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const DeltaF3Physical* physical = map->GetBin(bin);
    const unsigned short* boneOffsets = map->mBoneOffsets;
    COORD4 step;
    unsigned char bones[MAX_MASKED_TRACKS];
    int i = 0;
    if (map->mNumBoneOffsets != 0) {
        do {
            bones[i] = boneOffsets[i] / FLOATS_PER_BONE;
            i++;
        } while (i < map->mNumBoneOffsets);
    }
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        COORD4* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || restart) {
        for (i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                mDecodeTable[i].Unpack(physical[i], mCurrentSamples[i]);
            }
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        const DeltaF3Delta* delta = map->GetDelta(physical, cachedBinFrame);
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mDecodeTable[i].UnpackStep(delta[i], step);
                    mCurrentSamples[i].x += step.x;
                    mCurrentSamples[i].y += step.y;
                    mCurrentSamples[i].z += step.z;
                }
            }
            delta = (const DeltaF3Delta*)((const char*)delta + deltaSize);
        }
    } else if (cachedBinFrame > binFrame) {
        const DeltaF3Delta* delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (int f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mDecodeTable[i].UnpackStep(delta[i], step);
                    mCurrentSamples[i].x -= step.x;
                    mCurrentSamples[i].y -= step.y;
                    mCurrentSamples[i].z -= step.z;
                }
            }
            delta = (const DeltaF3Delta*)((const char*)delta - deltaSize);
        }
    }
    mKey = key;
    bool interpolate;
    float weight = 1.0f;
    if (map->mFrameNumbers == 0) {
        interpolate = time != wholeFrames;
        if (interpolate) {
            weight = time - wholeFrames;
        }
    } else if (key == 0) {
        interpolate = time != 0.0f;
        if (interpolate) {
            weight = time / (float)map->mFrameNumbers[0];
        }
    } else {
        float keyTime = (float)map->mFrameNumbers[key - 1];
        interpolate = time != keyTime;
        if (interpolate) {
            weight = (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    const unsigned short* offsets = map->mBoneOffsets;
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        physical = map->GetBin(nextBin);
        const DeltaF3Physical* next = physical;
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                if (mask->IsBoneSet(bones[i])) {
                    pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                    pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                    pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                }
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, next++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        mDecodeTable[i].Unpack(*next, mNextSamples[i]);
                        mNextKey = nextKey;
                        pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                        pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                        pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                    }
                }
            } else {
                const DeltaF3Delta* delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        COORD4 step;
                        mDecodeTable[i].UnpackStep(delta[i], step);
                        mNextKey = nextKey;
                        mNextSamples[i].x = mCurrentSamples[i].x + step.x;
                        mNextSamples[i].y = mCurrentSamples[i].y + step.y;
                        mNextSamples[i].z = mCurrentSamples[i].z + step.z;
                        pose[*offsets] = step.x * weight + mCurrentSamples[i].x;
                        pose[*offsets + 1] = step.y * weight + mCurrentSamples[i].y;
                        pose[*offsets + 2] = step.z * weight + mCurrentSamples[i].z;
                    }
                }
            }
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                *(COORD3*)&pose[offsets[i]] = *(COORD3*)&mCurrentSamples[i];
            }
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            unsigned short offset = *place++;
            if (mask->IsBoneSet(offset / FLOATS_PER_BONE)) {
                pose[offset++] = *constValues++;
                pose[offset++] = *constValues++;
                pose[offset] = *constValues++;
            } else {
                constValues += 3;
            }
        }
    }
    return true;
}

// Finds the parts of the map and makes room for one set of rotations.
inline void FnDeltaQ::InitBuffersAsRequired() {
    if (mBins == 0) {
        DeltaQ* map = (DeltaQ*)mMap;
        DeltaQRange* ranges = map->mRanges;
        mBins = (unsigned char*)&ranges[map->mNumBones];
        mConstBones = map->GetConstBoneIdx();
        mConstRotations = map->GetConstPhysical();
        mBinSize = map->GetBinSize();
        if (map->mNumBones != 0) {
            mSampleBuffer = (COORD4*)gMemoryPoolManager->NewBlockAux(map->mNumBones * sizeof(COORD4));
            mRotations = mSampleBuffer;
            mRanges = ranges;
        }
    }
}

// Mixes two rotations part by part and brings the result back to length 1.
static inline void LerpNormalize(const COORD4& from, const COORD4& to, float weight,
                                 COORD4& result) {
    COORD4 blended;
    Lerp(from, to, weight, blended);
    QuatNormalize(blended);
    result = blended;
}

// Puts the rotations at a time into a pose, in the way of FnDeltaQFast::EvalSQT. The rotations of
// the next key are not kept.
bool FnDeltaQ::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask != 0) {
        return EvalSQTMasked(time, mask, pose);
    }
    InitBuffersAsRequired();
    DeltaQ* map = (DeltaQ*)mMap;
    if (map->mNumBones != 0) {
        int frame = (int)time;
        int wholeFrames = frame;
        int key;
        if (map->mFrameNumbers == 0) {
            if (frame < 0) {
                key = 0;
            } else if (frame >= map->mNumFrames) {
                key = map->mNumFrames - 1;
            } else {
                key = frame;
            }
        } else {
            if (frame < map->mFrameNumbers[0]) {
                key = 0;
            } else {
                int last;
                if (mKey <= 0) {
                    last = 0;
                } else {
                    last = mKey - 1;
                }
                if (map->mFrameNumbers[last] <= frame) {
                    while (last < map->mNumFrames - 2 &&
                           map->mFrameNumbers[last + 1] <= frame) {
                        last++;
                    }
                } else {
                    while (last > 0 && map->mFrameNumbers[last] > frame) {
                        last--;
                    }
                }
                key = last + 1;
            }
        }
        int binShift = map->mBinShift;
        int bin = key >> binShift;
        int cachedBin = mKey >> binShift;
        int binMask = map->GetBinMask();
        int binFrame = key & binMask;
        DeltaQPhysical* physical = (DeltaQPhysical*)(mBins + bin * mBinSize);
        const unsigned char* bones = map->mBones;
        COORD4 step;
        bool restart = key < mKey && !gStepsBack;
        int cachedBinFrame;
        if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
            for (int i = 0; i < map->mNumBones; i++) {
                physical[i].Unpack(mRotations[i]);
            }
            cachedBinFrame = 0;
        } else if (key < mKey) {
            // Backwards and forwards start from the same frame.
            cachedBinFrame = mKey & binMask;
        } else {
            cachedBinFrame = mKey & binMask;
        }
        int nextKey = key + 1;
        if (cachedBinFrame < binFrame) {
            DeltaQDelta* delta =
                (DeltaQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
            for (int frame = cachedBinFrame; frame < binFrame; frame++) {
                for (int i = 0; i < map->mNumBones; i++) {
                    DeltaQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    mRotations[i].x += step.x;
                    mRotations[i].y += step.y;
                    mRotations[i].z += step.z;
                    delta++;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                QuatFindW(mRotations[i], delta->mNegativeW);
                delta++;
            }
        } else if (cachedBinFrame > binFrame) {
            DeltaQDelta* delta = (DeltaQDelta*)(physical + map->mNumBones) +
                                 (cachedBinFrame * map->mNumBones - 1);
            for (int frame = cachedBinFrame - 1; frame >= binFrame; frame--) {
                for (int i = map->mNumBones - 1; i >= 0; i--) {
                    DeltaQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    mRotations[i].x -= step.x;
                    mRotations[i].y -= step.y;
                    mRotations[i].z -= step.z;
                    delta--;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                QuatFindW(mRotations[i], delta->mNegativeW);
                delta++;
            }
        }
        mKey = key;
        bool interpolate;
        float weight;
        if (map->mFrameNumbers == 0) {
            interpolate = time != wholeFrames;
            if (interpolate) {
                weight = time - wholeFrames;
            }
        } else if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)map->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)map->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)map->mFrameNumbers[key] - keyTime);
            }
        }
        if (interpolate && key < map->mNumFrames - 1) {
            int nextBin = nextKey >> binShift;
            DeltaQPhysical* nextPhysical = (DeltaQPhysical*)(mBins + nextBin * mBinSize);
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBones; i++) {
                    nextPhysical[i].Unpack(step);
                    LerpNormalize(mRotations[i], step, weight,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                }
            } else {
                DeltaQDelta* delta =
                    (DeltaQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
                for (int i = 0; i < map->mNumBones; i++) {
                    DeltaQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    step.x += mRotations[i].x;
                    step.y += mRotations[i].y;
                    step.z += mRotations[i].z;
                    QuatFindW(step, delta->mNegativeW);
                    LerpNormalize(mRotations[i], step, weight,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    delta++;
                }
            }
        } else {
            for (int i = 0; i < map->mNumBones; i++) {
                *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4] = mRotations[i];
            }
        }
    }
    if (map->mNumConstBones != 0) {
        for (int i = 0; i < map->mNumConstBones; i++) {
            mConstRotations[i].Unpack(*(COORD4*)&pose[mConstBones[i] * FLOATS_PER_BONE + 4]);
        }
    }
    return true;
}

// The same for the bones of a mask only.
bool FnDeltaQ::EvalSQTMasked(float time, const BoneMask* mask, float* pose) {
    InitBuffersAsRequired();
    DeltaQ* map = (DeltaQ*)mMap;
    if (map->mNumBones != 0) {
        int frame = (int)time;
        int wholeFrames = frame;
        int key;
        if (map->mFrameNumbers == 0) {
            if (frame < 0) {
                key = 0;
            } else if (frame >= map->mNumFrames) {
                key = map->mNumFrames - 1;
            } else {
                key = frame;
            }
        } else {
            if (frame < map->mFrameNumbers[0]) {
                key = 0;
            } else {
                int last;
                if (mKey <= 0) {
                    last = 0;
                } else {
                    last = mKey - 1;
                }
                if (map->mFrameNumbers[last] <= frame) {
                    while (last < map->mNumFrames - 2 &&
                           map->mFrameNumbers[last + 1] <= frame) {
                        last++;
                    }
                } else {
                    while (last > 0 && map->mFrameNumbers[last] > frame) {
                        last--;
                    }
                }
                key = last + 1;
            }
        }
        int binShift = map->mBinShift;
        int bin = key >> binShift;
        int cachedBin = mKey >> binShift;
        int binMask = map->GetBinMask();
        int binFrame = key & binMask;
        DeltaQPhysical* physical = (DeltaQPhysical*)(mBins + bin * mBinSize);
        const unsigned char* bones = map->mBones;
        COORD4 step;
        bool restart = key < mKey && !gStepsBack;
        int cachedBinFrame;
        if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    physical[i].Unpack(mRotations[i]);
                }
            }
            cachedBinFrame = 0;
        } else if (key < mKey) {
            // Backwards and forwards start from the same frame.
            cachedBinFrame = mKey & binMask;
        } else {
            cachedBinFrame = mKey & binMask;
        }
        int nextKey = key + 1;
        if (cachedBinFrame < binFrame) {
            DeltaQDelta* delta =
                (DeltaQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
            for (int frame = cachedBinFrame; frame < binFrame; frame++) {
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        DeltaQScale scale;
                        mRanges[i].Unpack(scale);
                        delta->Unpack(scale, step);
                        mRotations[i].x += step.x;
                        mRotations[i].y += step.y;
                        mRotations[i].z += step.z;
                    }
                    delta++;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    QuatFindW(mRotations[i], delta->mNegativeW);
                }
                delta++;
            }
        } else if (cachedBinFrame > binFrame) {
            DeltaQDelta* delta = (DeltaQDelta*)(physical + map->mNumBones) +
                                 (cachedBinFrame * map->mNumBones - 1);
            for (int frame = cachedBinFrame - 1; frame >= binFrame; frame--) {
                for (int i = map->mNumBones - 1; i >= 0; i--) {
                    if (mask->IsBoneSet(bones[i])) {
                        DeltaQScale scale;
                        mRanges[i].Unpack(scale);
                        delta->Unpack(scale, step);
                        mRotations[i].x -= step.x;
                        mRotations[i].y -= step.y;
                        mRotations[i].z -= step.z;
                    }
                    delta--;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    QuatFindW(mRotations[i], delta->mNegativeW);
                }
                delta++;
            }
        }
        mKey = key;
        bool interpolate;
        float weight;
        if (map->mFrameNumbers == 0) {
            interpolate = time != wholeFrames;
            if (interpolate) {
                weight = time - wholeFrames;
            }
        } else if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)map->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)map->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)map->mFrameNumbers[key] - keyTime);
            }
        }
        if (interpolate && key < map->mNumFrames - 1) {
            int nextBin = nextKey >> binShift;
            DeltaQPhysical* nextPhysical = (DeltaQPhysical*)(mBins + nextBin * mBinSize);
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        nextPhysical[i].Unpack(step);
                        LerpNormalize(mRotations[i], step, weight,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    }
                }
            } else {
                DeltaQDelta* delta =
                    (DeltaQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        DeltaQScale scale;
                        mRanges[i].Unpack(scale);
                        delta->Unpack(scale, step);
                        step.x += mRotations[i].x;
                        step.y += mRotations[i].y;
                        step.z += mRotations[i].z;
                        QuatFindW(step, delta->mNegativeW);
                        LerpNormalize(mRotations[i], step, weight,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    }
                    delta++;
                }
            }
        } else {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4] = mRotations[i];
                }
            }
        }
    }
    if (map->mNumConstBones != 0) {
        // EA's mistake: the mask is asked about the bones that move, not about those in
        // mConstBones. With more still bones than moving ones it also reads past mBones.
        const unsigned char* bones = map->mBones;
        for (int i = 0; i < map->mNumConstBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                mConstRotations[i].Unpack(
                    *(COORD4*)&pose[mConstBones[i] * FLOATS_PER_BONE + 4]);
            }
        }
    }
    // The other bones still have their rotations of an earlier key.
    mKey = -1;
    return true;
}

// The numbers of the bones that do not move. They follow the last bin, which can be short.
inline unsigned char* DeltaQ::GetConstBoneIdx() {
    int numBins = mNumFrames / (unsigned int)GetBinLength();
    DeltaQRange* ranges = mRanges;
    unsigned char* data = (unsigned char*)&ranges[mNumBones] + GetBinSize() * numBins;
    int rest = mNumFrames - numBins * GetBinLength();
    if (rest > 0) {
        data += GetFramesSize(rest);
    }
    return data;
}

// Their rotations, from the next even address.
inline DeltaQPhysical* DeltaQ::GetConstPhysical() {
    return (DeltaQPhysical*)(((int)GetConstBoneIdx() + mNumConstBones + 1) & ~1);
}

// The same as FnDeltaF3::EvalSQT for single values.
bool FnDeltaF1::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mCurrentSamples == 0) {
        InitBuffersAsRequired();
    }
    if (mask != 0) {
        return EvalSQTMask(time, pose, mask);
    }
    if (mCachedMask != 0) {
        mCachedMask = 0;
        mNextKey = mKey = -1;
    }
    const DeltaF1* map = (const DeltaF1*)mMap;
    int frame = (int)time;
    int wholeFrames = frame;
    int key;
    if (map->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= map->mNumFrames) {
            key = map->mNumFrames - 1;
        } else {
            key = frame;
        }
    } else {
        if (frame < map->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last;
            if (mKey <= 0) {
                last = 0;
            } else {
                last = mKey - 1;
            }
            if (map->mFrameNumbers[last] <= frame) {
                while (last < map->mNumFrames - 2 && map->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && map->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
    }
    int binShift = map->mBinShift;
    int numBones = map->mNumBoneOffsets;
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const unsigned short* physical = map->GetBin(bin);
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        float* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            mCurrentSamples[i] = mDecodeTable[i].Unpack(physical[i]);
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        const unsigned char* delta = map->GetDelta(physical, cachedBinFrame);
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mCurrentSamples[i] += mDecodeTable[i].UnpackStep(delta[i]);
            }
            delta += numBones;
        }
    } else if (cachedBinFrame > binFrame) {
        const unsigned char* delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (int f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mCurrentSamples[i] -= mDecodeTable[i].UnpackStep(delta[i]);
            }
            delta -= numBones;
        }
    }
    mKey = key;
    bool interpolate;
    float weight = 1.0f;
    if (map->mFrameNumbers == 0) {
        interpolate = time != wholeFrames;
        if (interpolate) {
            weight = time - wholeFrames;
        }
    } else if (key == 0) {
        interpolate = time != 0.0f;
        if (interpolate) {
            weight = time / (float)map->mFrameNumbers[0];
        }
    } else {
        float keyTime = (float)map->mFrameNumbers[key - 1];
        interpolate = time != keyTime;
        if (interpolate) {
            weight = (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    const unsigned short* offsets = map->mBoneOffsets;
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        physical = map->GetBin(nextBin);
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    mNextSamples[i] = mDecodeTable[i].Unpack(physical[i]);
                    pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                }
            } else {
                const unsigned char* delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    mNextSamples[i] = mCurrentSamples[i] + mDecodeTable[i].UnpackStep(delta[i]);
                    pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                }
            }
            mNextKey = nextKey;
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            pose[offsets[i]] = mCurrentSamples[i];
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            unsigned short offset = *place++;
            pose[offset] = *constValues++;
        }
    }
    return true;
}

// The same as EvalSQT for the bones of a mask.
bool FnDeltaF1::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mNextKey = mKey = -1;
    }
    const DeltaF1* map = (const DeltaF1*)mMap;
    int frame = (int)time;
    int wholeFrames = frame;
    int key;
    if (map->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= map->mNumFrames) {
            key = map->mNumFrames - 1;
        } else {
            key = frame;
        }
    } else {
        if (frame < map->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last;
            if (mKey <= 0) {
                last = 0;
            } else {
                last = mKey - 1;
            }
            if (map->mFrameNumbers[last] <= frame) {
                while (last < map->mNumFrames - 2 && map->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && map->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
    }
    int binShift = map->mBinShift;
    int numBones = map->mNumBoneOffsets;
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const unsigned short* physical = map->GetBin(bin);
    const unsigned short* boneOffsets = map->mBoneOffsets;
    unsigned char bones[MAX_MASKED_TRACKS];
    int i = 0;
    if (numBones != 0) {
        do {
            bones[i] = boneOffsets[i] / FLOATS_PER_BONE;
            i++;
        } while (i < map->mNumBoneOffsets);
    }
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        float* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || restart) {
        for (i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                mCurrentSamples[i] = mDecodeTable[i].Unpack(physical[i]);
            }
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    const unsigned char* delta;
    if (cachedBinFrame < binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame);
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mCurrentSamples[i] += mDecodeTable[i].UnpackStep(delta[i]);
                }
            }
            delta += numBones;
        }
    } else if (cachedBinFrame > binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (int f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mCurrentSamples[i] -= mDecodeTable[i].UnpackStep(delta[i]);
                }
            }
            delta -= numBones;
        }
    }
    mKey = key;
    bool interpolate;
    float weight = 1.0f;
    if (map->mFrameNumbers == 0) {
        interpolate = time != wholeFrames;
        if (interpolate) {
            weight = time - wholeFrames;
        }
    } else if (key == 0) {
        interpolate = time != 0.0f;
        if (interpolate) {
            weight = time / (float)map->mFrameNumbers[0];
        }
    } else {
        float keyTime = (float)map->mFrameNumbers[key - 1];
        interpolate = time != keyTime;
        if (interpolate) {
            weight = (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    const unsigned short* offsets = map->mBoneOffsets;
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        physical = map->GetBin(nextBin);
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                if (mask->IsBoneSet(bones[i])) {
                    pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                }
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        mNextSamples[i] = mDecodeTable[i].Unpack(physical[i]);
                        pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                    }
                }
            } else {
                delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        mNextSamples[i] = mCurrentSamples[i] + mDecodeTable[i].UnpackStep(delta[i]);
                        pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                    }
                }
            }
            mNextKey = nextKey;
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                pose[offsets[i]] = mCurrentSamples[i];
            }
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            unsigned short offset = *place++;
            if (mask->IsBoneSet(offset / FLOATS_PER_BONE)) {
                pose[offset] = *constValues++;
            } else {
                constValues++;
            }
        }
    }
    return true;
}

// The rotation a followed by the rotation b, where a turns about x only.
static inline void QuatMultiplyByX(const COORD4& a, const COORD4& b, COORD4& result) {
    result.x = a.x * b.w + a.w * b.x;
    result.y = a.x * b.z + a.w * b.y;
    result.z = -a.x * b.y + a.w * b.z;
    result.w = -a.x * b.x + a.w * b.w;
}

// The same where a turns about x only and b about y only.
static inline void QuatMultiplyXY(const COORD4& a, const COORD4& b, COORD4& result) {
    result.x = a.x * b.w;
    result.y = a.w * b.y;
    result.z = -a.x * b.y;
    result.w = a.w * b.w;
}

// The same where b turns about z only.
static inline void QuatMultiplyZ(const COORD4& a, const COORD4& b, COORD4& result) {
    result.x = a.x * b.w - a.y * b.z;
    result.y = a.x * b.z + a.y * b.w;
    result.z = a.z * b.w + a.w * b.z;
    result.w = -a.z * b.z + a.w * b.w;
}

// Three rotations: a about x, then b about y, then c about z.
static inline void QuatMultiplyXYZ(const COORD4& a, const COORD4& b, const COORD4& c,
                                   COORD4& result) {
    COORD4 ab;
    QuatMultiplyXY(a, b, ab);
    QuatMultiplyZ(ab, c, result);
}

// Finds the parts of the map, makes room for the rotations and works out the turns that do not
// change.
inline void FnDeltaSingleQ::InitBuffersAsRequired() {
    if (mRotations == 0) {
        DeltaSingleQ* map = (DeltaSingleQ*)mMap;
        map->GetBins(mBins);
        mBinSize = map->GetBinSize();
        mSampleBuffer = (COORD4*)gMemoryPoolManager->NewBlockAux(map->mNumBones * sizeof(COORD4));
        mRotations = mSampleBuffer;
        mRanges = map->mRanges;
        mBefore = (COORD4*)gMemoryPoolManager->NewBlockAux(map->mNumBones * sizeof(COORD4));
        mAfter = (COORD4*)gMemoryPoolManager->NewBlockAux(map->mNumBones * sizeof(COORD4));
        for (int i = 0; i < map->mNumBones; i++) {
            float angles[3];
            DeltaSingleQScale scale;
            mRanges[i].Unpack(scale);
            const DeltaSingleQScale& bone = scale;
            if (bone.mAxis == TurnAxis::X) {
                mBefore[i].x = 0.0f;
                mBefore[i].y = 0.0f;
                mBefore[i].z = 0.0f;
                mBefore[i].w = 1.0f;
                angles[0] = 0.0f;
                angles[1] = bone.mAngles[0];
                angles[2] = bone.mAngles[1];
                EulerToQuat(angles, &mAfter[i].x);
            } else if (bone.mAxis == TurnAxis::Y) {
                angles[0] = bone.mAngles[0];
                angles[1] = angles[2] = 0.0f;
                EulerToQuat(angles, &mBefore[i].x);
                angles[0] = angles[1] = 0.0f;
                angles[2] = bone.mAngles[1];
                EulerToQuat(angles, &mAfter[i].x);
            } else {
                angles[0] = bone.mAngles[0];
                angles[1] = bone.mAngles[1];
                angles[2] = 0.0f;
                EulerToQuat(angles, &mBefore[i].x);
                mAfter[i].x = 0.0f;
                mAfter[i].y = 0.0f;
                mAfter[i].z = 0.0f;
                mAfter[i].w = 1.0f;
            }
        }
    }
}

// Puts the rotations at a time into a pose, in the way of FnDeltaQ::EvalSQT, for bones that turn
// about one axis. Going backwards always starts at the first frame of the bin.
bool FnDeltaSingleQ::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask != 0) {
        return EvalSQTMasked(time, mask, pose);
    }
    InitBuffersAsRequired();
    DeltaSingleQ* map = (DeltaSingleQ*)mMap;
    int frame = (int)time;
    int wholeFrames = frame;
    int key;
    if (map->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= map->mNumFrames) {
            key = map->mNumFrames - 1;
        } else {
            key = frame;
        }
    } else {
        if (frame < map->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last;
            if (mKey <= 0) {
                last = 0;
            } else {
                last = mKey - 1;
            }
            if (map->mFrameNumbers[last] <= frame) {
                while (last < map->mNumFrames - 2 &&
                       map->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && map->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
    }
    int binShift = map->mBinShift;
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    DeltaSingleQPhysical* physical = (DeltaSingleQPhysical*)(mBins + bin * mBinSize);
    const unsigned char* bones = map->mBones;
    int cachedBinFrame;
    if (mKey == -1 || bin != cachedBin || key < mKey) {
        for (int i = 0; i < map->mNumBones; i++) {
            physical[i].Unpack(mRanges[i].mAxis, mRotations[i]);
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        DeltaSingleQDelta* delta =
            (DeltaSingleQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                DeltaSingleQScale scale;
                mRanges[i].Unpack(scale);
                delta->Unpack(scale, step);
                mRotations[i].x += step.x;
                mRotations[i].y += step.y;
                mRotations[i].z += step.z;
                mRotations[i].w += step.w;
                delta++;
            }
        }
    }
    mKey = key;
    bool interpolate;
    float weight;
    if (map->mFrameNumbers == 0) {
        interpolate = time != wholeFrames;
        if (interpolate) {
            weight = time - wholeFrames;
        }
    } else if (key == 0) {
        interpolate = time != 0.0f;
        if (interpolate) {
            weight = time / (float)map->mFrameNumbers[0];
        }
    } else {
        float keyTime = (float)map->mFrameNumbers[key - 1];
        interpolate = time != keyTime;
        if (interpolate) {
            weight = (time - keyTime) /
                     ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        DeltaSingleQPhysical* nextPhysical =
            (DeltaSingleQPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                COORD4 rotation;
                nextPhysical[i].Unpack(mRanges[i].mAxis, step);
                LerpNormalize(mRotations[i], step, weight, rotation);
                switch (mRanges[i].mAxis) {
                case TurnAxis::X:
                    QuatMultiplyByX(rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Y:
                    QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Z:
                default:
                    QuatMultiplyZ(mBefore[i], rotation,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                }
            }
        } else {
            DeltaSingleQDelta* delta =
                (DeltaSingleQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                COORD4 rotation;
                DeltaSingleQScale scale;
                mRanges[i].Unpack(scale);
                delta->Unpack(scale, step);
                step.x += mRotations[i].x;
                step.y += mRotations[i].y;
                step.z += mRotations[i].z;
                step.w += mRotations[i].w;
                LerpNormalize(mRotations[i], step, weight, rotation);
                switch (mRanges[i].mAxis) {
                case TurnAxis::X:
                    QuatMultiplyByX(rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Y:
                    QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Z:
                default:
                    QuatMultiplyZ(mBefore[i], rotation,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                }
                delta++;
            }
        }
    } else {
        for (int i = 0; i < map->mNumBones; i++) {
            switch (mRanges[i].mAxis) {
            case TurnAxis::X:
                QuatMultiplyByX(mRotations[i], mAfter[i],
                                *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                break;
            case TurnAxis::Y:
                QuatMultiplyXYZ(mBefore[i], mRotations[i], mAfter[i],
                                *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                break;
            case TurnAxis::Z:
            default:
                QuatMultiplyZ(mBefore[i], mRotations[i],
                              *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                break;
            }
        }
    }
    return true;
}

// The same for the bones of a mask only. EA's mistake: unlike FnDeltaQ::EvalSQTMasked it keeps the
// key it reached, so the next call can take rotations of other bones that belong to an earlier key.
bool FnDeltaSingleQ::EvalSQTMasked(float time, const BoneMask* mask, float* pose) {
    InitBuffersAsRequired();
    DeltaSingleQ* map = (DeltaSingleQ*)mMap;
    int frame = (int)time;
    int wholeFrames = frame;
    int key;
    if (map->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= map->mNumFrames) {
            key = map->mNumFrames - 1;
        } else {
            key = frame;
        }
    } else {
        if (frame < map->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last;
            if (mKey <= 0) {
                last = 0;
            } else {
                last = mKey - 1;
            }
            if (map->mFrameNumbers[last] <= frame) {
                while (last < map->mNumFrames - 2 &&
                       map->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && map->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
    }
    int binShift = map->mBinShift;
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    DeltaSingleQPhysical* physical = (DeltaSingleQPhysical*)(mBins + bin * mBinSize);
    const unsigned char* bones = map->mBones;
    int cachedBinFrame;
    if (mKey == -1 || bin != cachedBin || key < mKey) {
        for (int i = 0; i < map->mNumBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                physical[i].Unpack(mRanges[i].mAxis, mRotations[i]);
            }
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        DeltaSingleQDelta* delta =
            (DeltaSingleQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    DeltaSingleQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    mRotations[i].x += step.x;
                    mRotations[i].y += step.y;
                    mRotations[i].z += step.z;
                    mRotations[i].w += step.w;
                }
                delta++;
            }
        }
    }
    mKey = key;
    bool interpolate;
    float weight;
    if (map->mFrameNumbers == 0) {
        interpolate = time != wholeFrames;
        if (interpolate) {
            weight = time - wholeFrames;
        }
    } else if (key == 0) {
        interpolate = time != 0.0f;
        if (interpolate) {
            weight = time / (float)map->mFrameNumbers[0];
        }
    } else {
        float keyTime = (float)map->mFrameNumbers[key - 1];
        interpolate = time != keyTime;
        if (interpolate) {
            weight = (time - keyTime) /
                     ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        DeltaSingleQPhysical* nextPhysical =
            (DeltaSingleQPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    COORD4 rotation;
                    nextPhysical[i].Unpack(mRanges[i].mAxis, step);
                    LerpNormalize(mRotations[i], step, weight, rotation);
                    switch (mRanges[i].mAxis) {
                    case TurnAxis::X:
                        QuatMultiplyByX(rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Y:
                        QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Z:
                    default:
                        QuatMultiplyZ(mBefore[i], rotation,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    }
                }
            }
        } else {
            DeltaSingleQDelta* delta =
                (DeltaSingleQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    COORD4 rotation;
                    DeltaSingleQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    step.x += mRotations[i].x;
                    step.y += mRotations[i].y;
                    step.z += mRotations[i].z;
                    step.w += mRotations[i].w;
                    LerpNormalize(mRotations[i], step, weight, rotation);
                    switch (mRanges[i].mAxis) {
                    case TurnAxis::X:
                        QuatMultiplyByX(rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Y:
                        QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Z:
                    default:
                        QuatMultiplyZ(mBefore[i], rotation,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    }
                }
                delta++;
            }
        }
    } else {
        for (int i = 0; i < map->mNumBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                switch (mRanges[i].mAxis) {
                case TurnAxis::X:
                    QuatMultiplyByX(mRotations[i], mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Y:
                    QuatMultiplyXYZ(mBefore[i], mRotations[i], mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Z:
                default:
                    QuatMultiplyZ(mBefore[i], mRotations[i],
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                }
            }
        }
    }
    return true;
}

// Puts the palette's pose at a time into a pose. Between two keys the weight follows a smooth
// curve. A palette lists its values from the first bone, and the loops run from the last.
bool FnPoseAnim::EvalPose(float time, const PosePaletteBank* palette, float* pose) {
    const PoseAnim* channel = (const PoseAnim*)mMap;
    int frame = (int)time;
    bool interpolate = false;
    float weight = 0.0f;
    int key;
    int i;
    if (time <= channel->mFrameNumbers[0]) {
        key = 0;
    } else {
        if (time >= channel->mFrameNumbers[channel->mNumFrames - 1]) {
            key = channel->mNumFrames - 1;
        } else {
            const unsigned short* frameNumbers = channel->mFrameNumbers;
            key = mKeyIndex;
            if (frameNumbers[key] <= frame) {
                while (key < channel->mNumFrames - 1 && frameNumbers[key + 1] <= frame) {
                    key++;
                }
            } else {
                while (key > 0 && frameNumbers[key] > frame) {
                    key--;
                }
            }
            if (channel->mNumFrames != 0) {
                float keyTime = (float)frameNumbers[key];
                interpolate = time != keyTime;
                if (interpolate) {
                    weight = (time - keyTime) /
                             ((float)frameNumbers[key + 1] - keyTime);
                }
            }
        }
    }
    mKeyIndex = key;
    const PosePalette* poses = palette->mPalettes[channel->mPalette];
    int index = channel->mPoses[key];
    const float* values = poses->mPoses;
    int numRotations = poses->mNumRotations;
    int numPositions = poses->mNumPositions;
    const unsigned short* offsets = poses->mOffsets;
    if (interpolate) {
        int nextIndex = channel->mPoses[key + 1];
        weight = weight * ((3.0f - 2.0f * weight) * weight);
        int from = (index + 1) * ((numRotations + numPositions) * 4) - 4;
        int to = (nextIndex + 1) * ((numRotations + numPositions) * 4) - 4;
        for (i = numPositions - 1; i >= 0; i--) {
            int offset = offsets[numRotations + i];
            pose[offset] = (values[to] - values[from]) * weight + values[from];
            pose[offset + 1] = (values[to + 1] - values[from + 1]) * weight + values[from + 1];
            pose[offset + 2] = (values[to + 2] - values[from + 2]) * weight + values[from + 2];
            from -= 4;
            to -= 4;
        }
        for (i = numRotations - 1; i >= 0; i--) {
            QuatBlend(*(const COORD4*)&values[from], *(const COORD4*)&values[to], weight,
                      *(COORD4*)&pose[offsets[i]]);
            from -= 4;
            to -= 4;
        }
    } else {
        int from = (index + 1) * ((numRotations + numPositions) * 4) - 4;
        for (i = numPositions - 1; i >= 0; i--) {
            int offset = offsets[numRotations + i];
            pose[offset] = values[from];
            pose[offset + 1] = values[from + 1];
            pose[offset + 2] = values[from + 2];
            from -= 4;
        }
        for (i = numRotations - 1; i >= 0; i--) {
            int offset = offsets[i];
            pose[offset] = values[from];
            pose[offset + 1] = values[from + 1];
            pose[offset + 2] = values[from + 2];
            pose[offset + 3] = values[from + 3];
            from -= 4;
        }
    }
    return true;
}

} // namespace EAGLAnim
