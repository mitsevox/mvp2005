#ifndef EAGL_ANIM_RAWPOSECHANNEL_H
#define EAGL_ANIM_RAWPOSECHANNEL_H

#include "eagl/anim/AnimMemoryMap.h"

namespace EAGLAnim {

class BoneMask;

// A track of whole poses. A list says what each bone stores: the number of values, then the kind of
// each value. Loading the track puts the function that reads the value in place of its kind. The
// list is there twice, for reading one frame and for blending two. The frames follow.
class RawPoseChannel : public AnimMemoryMap {
public:
    typedef void (*ReadFunction)(float*& data, float* bone);
    typedef void (*BlendFunction)(float weight, float*& data, float*& nextData, float* bone);

    enum ChannelType {
        QUAT_F4, // A rotation.
        EUL_F3,  // A rotation as three angles.
        TRAN_F3  // A translation.
    };

    union Layout {
        int mCount;
        ChannelType mType;
        ReadFunction mRead;
        BlendFunction mBlend;
    };

    static void InitAnimMemoryMap(AnimMemoryMap* map);
    void Eval(float time, float* pose, bool interpolate, const BoneMask* mask);
    void EvalFrame(int frame, float* pose, const BoneMask* mask);

    int mNumLayoutWords; // In one of the two lists.
    int mFrameSize; // In numbers.
    int mNumFrames;
    Layout mLayout[1];
};

} // namespace EAGLAnim

#endif
