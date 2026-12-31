#ifndef EAGL_ANIM_DELTAF3_H
#define EAGL_ANIM_DELTAF3_H

#include "eagl/anim/AnimMemoryMap.h"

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

} // namespace EAGLAnim

#endif
