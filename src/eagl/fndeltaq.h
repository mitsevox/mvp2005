#ifndef EAGL_FNDELTAQ_H
#define EAGL_FNDELTAQ_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// Finds the fourth part of a rotation of length 1 from the other three. Three parts that are too
// long already are cut to length 1.
static inline void QuatFindW(COORD4& q, int negative) {
    float sum = q.x * q.x + q.y * q.y + q.z * q.z;
    if (sum > 1.0f) {
        float length = sqrtf(sum);
        q.x /= length;
        q.y /= length;
        q.z /= length;
        q.w = 0.0f;
    } else {
        q.w = sqrtf(1.0f - sum);
        if (negative > 0) {
            q.w = -q.w;
        }
    }
}

// The range of a bone's steps, written out for the player.
struct DeltaQScale {
    COORD3 mMin;
    COORD3 mSpan;
};

// The same as the map stores it: whole numbers for -1 to 1 and for 0 to 2.
struct DeltaQRange {
    unsigned short mMin[3];
    unsigned short mSpan[3];

    void Unpack(DeltaQScale& scale) const {
        scale.mMin.x = mMin[0] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.y = mMin[1] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.z = mMin[2] * (2.0f / 65535.0f) - 1.0f;
        scale.mSpan.x = mSpan[0] * (2.0f / 65535.0f);
        scale.mSpan.y = mSpan[1] * (2.0f / 65535.0f);
        scale.mSpan.z = mSpan[2] * (2.0f / 65535.0f);
    }
};

// A whole rotation without its fourth part: that one follows from the other three and its sign.
struct DeltaQPhysical {
    unsigned short mX : 15;
    unsigned short mNegativeW : 1;
    unsigned short mY;
    unsigned short mZ;

    void Unpack(COORD4& rotation) const {
        rotation.x = mX * (2.0f / 32767.0f) - 1.0f;
        rotation.y = mY * (2.0f / 65535.0f) - 1.0f;
        rotation.z = mZ * (2.0f / 65535.0f) - 1.0f;
        QuatFindW(rotation, mNegativeW);
    }
};

// The step from one frame's rotation to the next, with the sign of the fourth part after it.
struct DeltaQDelta {
    unsigned char mX : 7;
    unsigned char mNegativeW : 1;
    unsigned char mY;
    unsigned char mZ;

    void Unpack(const DeltaQScale& scale, COORD4& step) const {
        step.x = scale.mSpan.x * (1.0f / 127.0f) * mX + scale.mMin.x;
        step.y = scale.mSpan.y * (1.0f / 255.0f) * mY + scale.mMin.y;
        step.z = scale.mSpan.z * (1.0f / 255.0f) * mZ + scale.mMin.z;
    }
};

// Rotations in bins, laid out like those of DeltaQFast.
class DeltaQ : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mNumConstBones;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
    unsigned char mBinShift;
    unsigned char mUnk11;
    DeltaQRange mRanges[1];

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    // The bytes that a number of frames take in a bin.
    int GetFramesSize(int numFrames) const {
        return mNumBones * (sizeof(DeltaQPhysical) + (numFrames - 1) * sizeof(DeltaQDelta));
    }
    int GetBinSize() const { return (GetFramesSize(GetBinLength()) + 1) & ~1; }
    unsigned char* GetConstBoneIdx();
    DeltaQPhysical* GetConstPhysical();
};

// Plays a track of rotations stored as steps. It keeps the rotations of the last key only.
class FnDeltaQ : public FnAnimWithMap {
public:
    FnDeltaQ();
    virtual ~FnDeltaQ();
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

    DeltaQRange* mRanges;
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mRotations;
    unsigned char* mConstBones;
    DeltaQPhysical* mConstRotations;
};

} // namespace EAGLAnim

#endif
