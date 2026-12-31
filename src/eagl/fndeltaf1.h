#ifndef EAGL_FNDELTAF1_H
#define EAGL_FNDELTAF1_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

namespace EAGLAnim {

// Single values in bins of 1 << mBinShift frames. A bin starts with a whole value of 16 bits for
// each bone; for every later frame it has one step of 8 bits for each bone. The bins follow the
// ranges. After them come the places of the values that do not change, and those values as floats.
class DeltaF1 : public AnimMemoryMap {
public:
    struct ChannelParameters {
        float mBase;
        float mRange;
        unsigned short mBias;
        unsigned short mDelta;
    };

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    int GetBinFrame(int frame) const { return frame & GetBinMask(); }
    int GetBinSize() const {
        int size = mNumBoneOffsets * sizeof(unsigned short);
        size += (GetBinLength() - 1) * mNumBoneOffsets;
        return (size + 1) & ~1;
    }
    const unsigned short* GetBin(int bin) const {
        const ChannelParameters* ranges = mChannelParameters;
        return (const unsigned short*)((const char*)&ranges[mNumBoneOffsets] + bin * GetBinSize());
    }
    // The steps from a frame of a bin to the next one.
    const unsigned char* GetDelta(const unsigned short* physical, int frame) const {
        return (const unsigned char*)(physical + mNumBoneOffsets) + frame * mNumBoneOffsets;
    }
    const unsigned short* GetConstBoneIdx() const {
        const ChannelParameters* ranges = mChannelParameters;
        int frames = mNumFrames >> mBinShift;
        const unsigned short* data =
            (const unsigned short*)((const char*)&ranges[mNumBoneOffsets] + GetBinSize() * frames);
        frames = GetBinFrame(mNumFrames);
        if (frames > 0) {
            data = (const unsigned short*)((mNumBoneOffsets * sizeof(unsigned short) + (int)data +
                                            (frames - 1) * mNumBoneOffsets + 1) & ~1);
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

// Plays a track of single values stored as steps, with the caches of FnDeltaQFast.
class FnDeltaF1 : public FnAnimWithMap {
public:
    FnDeltaF1();
    virtual ~FnDeltaF1();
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
        float mBase;
        float mAbsoluteStep;
        float mBias;
        float mDeltaStep;

        float Unpack(unsigned short physical) const { return physical * mAbsoluteStep + mBase; }
        float UnpackStep(unsigned char delta) const { return delta * mDeltaStep + mBias; }
    };

    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
    void InitBuffersAsRequired();

    int mKey; // The key that mCurrentSamples holds, -1 for none.
    float* mSampleBuffer;
    float* mCurrentSamples;
    int mNextKey; // The same for mNextSamples.
    float* mNextSampleBuffer;
    float* mNextSamples;
    const BoneMask* mCachedMask;
    DecodeParameters* mDecodeTable;
};

} // namespace EAGLAnim

#endif
