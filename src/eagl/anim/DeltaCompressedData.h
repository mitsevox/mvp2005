#ifndef EAGL_ANIM_DELTACOMPRESSEDDATA_H
#define EAGL_ANIM_DELTACOMPRESSEDDATA_H

#include "eagl/anim/AnimMemoryMap.h"

namespace EAGLAnim {

// How the steps of a channel are packed.
struct ChannelRange {
    float mBase;
    float mScale;
    float mFirst; // The value of the first frame.
};

// The channels of a packed track. Each frame stores only the step from the frame before it, in 4, 8
// or 16 bits a channel. The steps follow the ranges.
class DeltaCompressedData {
public:
    void DecompressValues(int start, int count, int from, int to, const float* previous,
                          float* values) const;
    void DecompressValuesIndexed(int start, int count, int from, int to, const float* previous,
                                 float* values, int groupSize, unsigned short* indices,
                                 float weight) const;
    void DecompressValues(int groupSize, int from, int to, const float* previous, float* values,
                          int numGroups, const unsigned short* groups) const;
    void DecompressValuesIndexed(int from, int to, const float* previous, float* values,
                                 int groupSize, unsigned short* indices, float weight,
                                 int numGroups, const unsigned short* groups) const;

    unsigned short mNumChannels;
    unsigned char mNumBits; // Of a step.
    ChannelRange mRanges[1];
};

// A packed track whose keys are at uneven times.
class KeyDeltaMap : public AnimMemoryMap {
public:
    unsigned short GetNumFrames() const { return mNumFrames; }

    const DeltaCompressedData* mData;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mBoneOffsets[1]; // Where each value or rotation goes in the pose.
};

// A packed track with a key for every frame.
class DeltaPlaybackMap : public AnimMemoryMap {
public:
    unsigned short GetNumFrames() const { return mNumFrames; }

    const DeltaCompressedData* mData;
    unsigned short mNumFrames;
    unsigned short mBoneOffsets[1]; // Where each group goes in the values.
};

} // namespace EAGLAnim

#endif
