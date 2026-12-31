#ifndef EAGL_ANIM_FNDELTAQFAST_H
#define EAGL_ANIM_FNDELTAQFAST_H

#pragma interface

#include "eagl/anim/BoneMask.h"
#include "eagl/anim/DeltaQFast.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/MemoryPoolManager.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// Plays a track of rotations stored as steps. It keeps the rotations of the last key and of the one
// after it, so that the next call adds only the steps in between. In progress: mUnk20 and mUnk2C
// are the places of the two sets when the track is bound; no code reads them.
class FnDeltaQFast : public FnAnimWithMap {
public:
    FnDeltaQFast();
    virtual ~FnDeltaQFast();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    // Makes room for the bones' scales and two sets of rotations, and writes out the scales.
    void InitBuffersAsRequired(DeltaQFast* channel) {
        if (channel->mNumBones != 0) {
            DeltaQFastRange* ranges = channel->mRanges;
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

    // The fast quaternion track's length in frames. With a frame list it ends at its last frame.
    virtual bool GetLength(float& length) const {
        const DeltaQFast* channel = (const DeltaQFast*)mMap;
        int frames = channel->mFrameNumbers == 0
                         ? channel->mNumFrames
                         : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
        length = frames;
        return true;
    }

    // Samples the entire quaternion delta pose at the end of the interval.
    virtual void Eval(float, float time, float* values) {
        EvalSQT(time, values, 0);
    }

    // Adds the fast quaternion track's animated bones to the shared selection.
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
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

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
    void AddDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                  COORD4* rotations);
    void SubDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                  COORD4* rotations);
    void AddDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                      COORD4* rotations, const BoneMask* mask);
    void SubDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                      COORD4* rotations, const BoneMask* mask);
    void UpdateNextQs(DeltaQFast* map, int key, int bin, int binFrame);
    void UpdateNextQsMask(DeltaQFast* map, int key, int bin, int binFrame, const BoneMask* mask);

    DeltaQFastScale* mScales; // One allocation holds the scales and both sets of rotations.
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mUnk20;
    COORD4* mRotations;
    int mNextKey; // The same for mNextRotations.
    COORD4* mUnk2C;
    COORD4* mNextRotations;
    unsigned char* mConstBones;
    DeltaQFastPhysical* mConstRotations;
    const BoneMask* mCachedMask;
};

} // namespace EAGLAnim

#endif
