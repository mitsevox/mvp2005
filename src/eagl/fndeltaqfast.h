#ifndef EAGL_FNDELTAQFAST_H
#define EAGL_FNDELTAQFAST_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// The smallest step of one bone's rotation in each of the four parts, and how far the steps spread.
struct DeltaQFastScale {
    COORD4 mMin;
    COORD4 mSpan;
};

// The same as the map stores it: whole numbers for -1 to 1 and for 0 to 2.
struct DeltaQFastRange {
    unsigned short mMin[4];
    unsigned short mSpan[4];

    void Unpack(DeltaQFastScale& scale) const {
        scale.mMin.x = mMin[0] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.y = mMin[1] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.z = mMin[2] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.w = mMin[3] * (2.0f / 65535.0f) - 1.0f;
        scale.mSpan.x = mSpan[0] * (2.0f / 65535.0f);
        scale.mSpan.y = mSpan[1] * (2.0f / 65535.0f);
        scale.mSpan.z = mSpan[2] * (2.0f / 65535.0f);
        scale.mSpan.w = mSpan[3] * (2.0f / 65535.0f);
    }
};

// A whole rotation, 12 bits for each part. The bits of the fourth part fill up the other three.
struct DeltaQFastPhysical {
    unsigned short mX : 12;
    unsigned short mW0 : 4;
    unsigned short mY : 12;
    unsigned short mW1 : 4;
    unsigned short mZ : 12;
    unsigned short mW2 : 4;

    void Unpack(COORD4& rotation) const {
        rotation.x = mX * (2.0f / 4095.0f) - 1.0f;
        rotation.y = mY * (2.0f / 4095.0f) - 1.0f;
        rotation.z = mZ * (2.0f / 4095.0f) - 1.0f;
        unsigned short w = (mW0 << 8) + (mW1 << 4) + mW2;
        rotation.w = w * (2.0f / 4095.0f) - 1.0f;
    }
};

// The step from one frame's rotation to the next, 6 bits for each part, packed the same way.
struct DeltaQFastDelta {
    unsigned char mX : 6;
    unsigned char mW0 : 2;
    unsigned char mY : 6;
    unsigned char mW1 : 2;
    unsigned char mZ : 6;
    unsigned char mW2 : 2;

    void Unpack(const DeltaQFastScale& scale, COORD4& step) const {
        step.x = scale.mSpan.x * (1.0f / 63.0f) * mX + scale.mMin.x;
        step.y = scale.mSpan.y * (1.0f / 63.0f) * mY + scale.mMin.y;
        step.z = scale.mSpan.z * (1.0f / 63.0f) * mZ + scale.mMin.z;
        unsigned char w = (mW0 << 4) + (mW1 << 2) + mW2;
        step.w = scale.mSpan.w * (1.0f / 63.0f) * w + scale.mMin.w;
    }
};

// Rotations in bins of 1 << mBinShift frames. A bin starts with a whole rotation for each bone; for
// every later frame it has one step for each bone. The bins follow the ranges. After them come the
// numbers of the bones that do not move and one whole rotation for each of those.
class DeltaQFast : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mNumConstBones;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
    unsigned char mBinShift;
    unsigned char mUnk11;
    DeltaQFastRange mRanges[1];

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    // The bytes that a number of frames take in a bin.
    int GetFramesSize(int numFrames) const {
        return mNumBones *
               (sizeof(DeltaQFastPhysical) + (numFrames - 1) * sizeof(DeltaQFastDelta));
    }
    int GetBinSize() const { return (GetFramesSize(GetBinLength()) + 1) & ~1; }
    unsigned char* GetConstBoneIdx();
    DeltaQFastPhysical* GetConstPhysical();
};

// Plays a track of rotations stored as steps. It keeps the rotations of the last key and of the one
// after it, so that the next call adds only the steps in between. In progress: mUnk20 and mUnk2C
// are the places of the two sets when the track is bound; no code reads them.
class FnDeltaQFast : public FnAnimWithMap {
public:
    FnDeltaQFast();
    virtual ~FnDeltaQFast();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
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
