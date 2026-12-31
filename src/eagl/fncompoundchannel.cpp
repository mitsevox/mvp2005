#include "eagl/fncompoundchannel.h"
#include "eagl/animmemorymap.h"
#include "eagl/attributeblock.h"
#include "eagl/bonemask.h"
#include "eagl/fnanim.h"
#include "eagl/fnphasechan.h"
#include "eagl/fnposeanim.h"
#include "eagl/fnraweventchannel.h"
#include "eagl/memorypoolmanager.h"

namespace EAGLAnim {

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

// Returns the compound map's attribute block.
const AttributeBlock* FnCompoundChannel::GetAttributeBlock() {
    return ((const CompoundChannel*)mMap)->mAttributes;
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

// Initializes the child maps before the compound channel can play.
void CompoundChannel::InitAnimMemoryMap(AnimMemoryMap* map) {
    CompoundChannel* channel = (CompoundChannel*)map;
    for (int i = channel->mNumChildren - 1; i >= 0; --i) {
        gMemoryPoolManager->InitAnimMemoryMapAux(channel->mChildren[i]);
    }
}

// Plays by seconds instead of frames, when the map says how many frames a second has.
void FnCompoundChannel::UseFPS(bool enabled) {
    mUseFPS = enabled;
    if (mFramesPerSecond == 0 && mUseFPS) {
        GetAttribute(AttributeId::FramesPerSecond, mFramesPerSecond);
    }
}

// Starts a fresh bone selection before collecting the child tracks.
bool FnCompoundChannel::GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last) {
    mask->SetAll(false);
    count = 0;
    return GetAnimatedBonesAux(mask, count, first, last);
}

} // namespace EAGLAnim
