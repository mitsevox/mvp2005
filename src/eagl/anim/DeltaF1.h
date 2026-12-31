#ifndef EAGL_ANIM_DELTAF1_H
#define EAGL_ANIM_DELTAF1_H

#include "eagl/anim/AnimMemoryMap.h"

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

} // namespace EAGLAnim

#endif
