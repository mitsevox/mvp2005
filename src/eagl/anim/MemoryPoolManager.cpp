#include "eagl/anim/MemoryPoolManager.h"
#include "eagl/anim/FnCompoundChannel.h"
#include "eagl/anim/FnDeltaChan.h"
#include "eagl/anim/FnDeltaF1.h"
#include "eagl/anim/FnDeltaF3.h"
#include "eagl/anim/FnDeltaQ.h"
#include "eagl/anim/FnDeltaQFast.h"
#include "eagl/anim/FnDeltaSingleQ.h"
#include "eagl/anim/FnEventBlender.h"
#include "eagl/anim/FnPhaseChan.h"
#include "eagl/anim/FnPoseBlender.h"
#include "eagl/anim/FnRawPoseChannel.h"
#include "eagl/anim/FnRawStateChan.h"
#include "eagl/anim/FnRunBlender.h"
#include "eagl/anim/FnStatelessF3.h"
#include "eagl/anim/FnStatelessQ.h"
#include "eagl/anim/FnTurnBlender.h"
#include "eagl/anim/PoseAnim.h"
#include "eagl/anim/RawPoseChannel.h"
#include "eagl/anim/StatelessF3.h"
#include "eagl/anim/StatelessQ.h"

#include "eagl/anim/FnRawEventChannel.h"
#include "eagl/anim/FnCsisEventChannel.h"
#include "eagl/anim/FnRawLinearChannel.h"
#include "eagl/anim/FnGraft.h"
#include "eagl/anim/FnPoseMirror.h"
#include "eagl/anim/FnCycle.h"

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

// What the pool's memory is called in the list of allocations.
static inline const char* GetPoolName() {
    return "EAGLAnim Memory Pool";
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

// Releasing the manager itself leaves the shared pool to CleanupAux.
MemoryPoolManager::~MemoryPoolManager() {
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
    gPoolStart = (char*)EAGLInternal::EAGLMalloc(size, GetPoolName());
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

} // namespace EAGLAnim
