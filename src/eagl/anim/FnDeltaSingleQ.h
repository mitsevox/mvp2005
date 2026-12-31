#ifndef EAGL_ANIM_FNDELTASINGLEQ_H
#define EAGL_ANIM_FNDELTASINGLEQ_H

#pragma interface

#include "eagl/anim/BoneMask.h"
#include "eagl/anim/DeltaSingleQ.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/MemoryPoolManager.h"
#include "eagl/animmath.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// Plays a track of rotations about one axis, stored as steps. It keeps the rotations of the last
// key only.
class FnDeltaSingleQ : public FnAnimWithMap {
public:
    FnDeltaSingleQ();
    virtual ~FnDeltaSingleQ();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    // Finds the parts of the map, makes room for the rotations and works out the turns that do not
    // change.
    void InitBuffersAsRequired() {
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

    // Attaches the map used by the single-quaternion delta sampler.
    virtual void SetAnimMemoryMap(AnimMemoryMap* map) {
        mMap = map;
    }

    // The last indexed frame determines the duration of a sparse channel.
    virtual bool GetLength(float& length) const {
        const DeltaSingleQ* channel = (const DeltaSingleQ*)mMap;
        int frames = channel->mFrameNumbers == 0
                         ? channel->mNumFrames
                         : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
        length = frames;
        return true;
    }

    // Samples the full delta pose at the end of the interval.
    virtual void Eval(float, float time, float* values) {
        EvalSQTMasked(time, 0, values);
    }

    // Adds the single-quaternion track's animated bones to the shared selection.
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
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

private:
    virtual bool EvalSQTMasked(float time, const BoneMask* mask, float* pose);

    DeltaSingleQRange* mRanges;
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mRotations;
    COORD4* mBefore; // For each bone: the turns that come before the one that plays,
    COORD4* mAfter;  // and those that come after it.
};

} // namespace EAGLAnim

#endif
