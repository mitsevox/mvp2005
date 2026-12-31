#ifndef EAGL_FNDELTASINGLEQ_H
#define EAGL_FNDELTASINGLEQ_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// Which axis a bone of DeltaSingleQ turns about while the animation plays.
namespace TurnAxis {
enum Enum {
    X = 0,
    Y = 1,
    Z = 2
};
}

// One bone of DeltaSingleQ: the two angles that do not change, and the range of its steps.
struct DeltaSingleQScale {
    float mAngles[2];
    float mMin[2]; // For the part of the turning axis and for the fourth part.
    float mSpan[2];
    unsigned char mAxis;
};

// The same as the map stores it: whole numbers for -pi to pi, for -1 to 1 and for 0 to 2.
struct DeltaSingleQRange {
    unsigned short mAngles[2];
    unsigned short mMin[2];
    unsigned short mSpan[2];
    unsigned short mAxis;

    void Unpack(DeltaSingleQScale& scale) const {
        scale.mMin[0] = mMin[0] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin[1] = mMin[1] * (2.0f / 65535.0f) - 1.0f;
        scale.mSpan[0] = mSpan[0] * (2.0f / 65535.0f);
        scale.mSpan[1] = mSpan[1] * (2.0f / 65535.0f);
        scale.mAxis = mAxis;
        scale.mAngles[0] = mAngles[0] * (2.0f * 3.1415927f / 65535.0f) + -3.1415927f;
        scale.mAngles[1] = mAngles[1] * (2.0f * 3.1415927f / 65535.0f) + -3.1415927f;
    }
};

// A rotation about one axis: the part of that axis and the fourth part.
struct DeltaSingleQPhysical {
    unsigned char mPart;
    unsigned char mW;

    void Unpack(int axis, COORD4& rotation) const {
        rotation.x = rotation.y = rotation.z = 0.0f;
        if (axis == TurnAxis::X) {
            rotation.x = mPart * (2.0f / 255.0f) - 1.0f;
        } else if (axis == TurnAxis::Y) {
            rotation.y = mPart * (2.0f / 255.0f) - 1.0f;
        } else {
            rotation.z = mPart * (2.0f / 255.0f) - 1.0f;
        }
        rotation.w = mW * (2.0f / 255.0f) - 1.0f;
    }
};

// The step from one frame's rotation to the next, 4 bits for each part.
struct DeltaSingleQDelta {
    unsigned char mPart : 4;
    unsigned char mW : 4;

    void Unpack(const DeltaSingleQScale& scale, COORD4& step) const {
        step.x = step.y = step.z = 0.0f;
        if (scale.mAxis == TurnAxis::X) {
            step.x = scale.mSpan[0] * (1.0f / 15.0f) * mPart + scale.mMin[0];
        } else if (scale.mAxis == TurnAxis::Y) {
            step.y = scale.mSpan[0] * (1.0f / 15.0f) * mPart + scale.mMin[0];
        } else {
            step.z = scale.mSpan[0] * (1.0f / 15.0f) * mPart + scale.mMin[0];
        }
        step.w = scale.mSpan[1] * (1.0f / 15.0f) * mW + scale.mMin[1];
    }
};

// Rotations of bones that turn about one axis only, in bins like those of DeltaQFast. The angles
// about the other two axes are the same for the whole animation.
class DeltaSingleQ : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mBinShift;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
    DeltaSingleQRange mRanges[1];

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    int GetBinSize() const {
        return (mNumBones * (sizeof(DeltaSingleQPhysical) +
                             (GetBinLength() - 1) * sizeof(DeltaSingleQDelta)) +
                1) &
               ~1;
    }
    // Where the bins start: behind the ranges.
    void GetBins(unsigned char*& bins) {
        DeltaSingleQRange* ranges = mRanges;
        bins = (unsigned char*)&ranges[mNumBones];
    }
};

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
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    virtual bool EvalSQTMasked(float time, const BoneMask* mask, float* pose);

    void InitBuffersAsRequired();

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
