#ifndef EAGL_FNDELTAF3_H
#define EAGL_FNDELTAF3_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// A whole position, 16 bits for each part.
struct DeltaF3Physical {
    unsigned short mX;
    unsigned short mY;
    unsigned short mZ;
};

// The step from one frame's position to the next, 8 bits for each part.
struct DeltaF3Delta {
    unsigned char mX;
    unsigned char mY;
    unsigned char mZ;
};

// Positions in bins, laid out like the single values of DeltaF1.
class DeltaF3 : public AnimMemoryMap {
public:
    struct ChannelParameters {
        float mBase[3];
        float mRange[3];
        unsigned short mBias[3];
        unsigned short mDelta[3];
    };

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    int GetBinFrame(int frame) const { return frame & GetBinMask(); }
    int GetDeltaSize() const { return mNumBoneOffsets * sizeof(DeltaF3Delta); }
    int GetBinSize() const {
        int size = mNumBoneOffsets * sizeof(DeltaF3Physical);
        size += (GetBinLength() - 1) * GetDeltaSize();
        return (size + 1) & ~1;
    }
    const DeltaF3Physical* GetBin(int bin) const {
        const ChannelParameters* ranges = mChannelParameters;
        return (const DeltaF3Physical*)((const char*)&ranges[mNumBoneOffsets] + bin * GetBinSize());
    }
    // The steps from a frame of a bin to the next one.
    const DeltaF3Delta* GetDelta(const DeltaF3Physical* physical, int frame) const {
        return (const DeltaF3Delta*)((const char*)(physical + mNumBoneOffsets) +
                                     frame * GetDeltaSize());
    }
    const unsigned short* GetConstBoneIdx() const {
        const ChannelParameters* ranges = mChannelParameters;
        int frames = mNumFrames >> mBinShift;
        const unsigned short* data =
            (const unsigned short*)((const char*)&ranges[mNumBoneOffsets] + GetBinSize() * frames);
        frames = GetBinFrame(mNumFrames);
        if (frames > 0) {
            int size = (frames - 1) * GetDeltaSize();
            data = (const unsigned short*)((mNumBoneOffsets * sizeof(DeltaF3Physical) + (int)data +
                                            size + 1) & ~1);
        }
        if (mNumBoneOffsets == 0) {
            data = (const unsigned short*)(((int)data + 1) & ~1);
        }
        return data;
    }
    const float* GetConstPhysical() const {
        int data = (int)GetConstBoneIdx();
        int size = mNumConstBones * sizeof(unsigned short);
        size += data;
        return (const float*)((size + 3) & ~3);
    }

    const unsigned short* mBoneOffsets;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mNumBoneOffsets;
    unsigned char mBinShift;
    unsigned char mNumConstBones;
    ChannelParameters mChannelParameters[1];
};

// Plays a track of positions stored as steps, with the caches of FnDeltaQFast.
class FnDeltaF3 : public FnAnimWithMap {
public:
    FnDeltaF3();
    virtual ~FnDeltaF3();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalAtTime(float time, float* values);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalVel2D(float time, float* velocity);

private:
    struct DecodeParameters {
        float mBase[3];
        float mAbsoluteStep[3];
        float mBias[3];
        float mDeltaStep[3];

        void Unpack(const DeltaF3Physical& physical, COORD4& position) const {
            position.x = physical.mX * mAbsoluteStep[0] + mBase[0];
            position.y = physical.mY * mAbsoluteStep[1] + mBase[1];
            position.z = physical.mZ * mAbsoluteStep[2] + mBase[2];
        }
        void UnpackStep(const DeltaF3Delta& delta, COORD4& step) const {
            step.x = delta.mX * mDeltaStep[0] + mBias[0];
            step.y = delta.mY * mDeltaStep[1] + mBias[1];
            step.z = delta.mZ * mDeltaStep[2] + mBias[2];
        }
    };

    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
    void InitBuffersAsRequired();

    int mKey; // The key that mCurrentSamples holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mCurrentSamples;
    int mNextKey; // The same for mNextSamples.
    COORD4* mNextSampleBuffer;
    COORD4* mNextSamples;
    const BoneMask* mCachedMask;
    DecodeParameters* mDecodeTable;
};

} // namespace EAGLAnim

#endif
