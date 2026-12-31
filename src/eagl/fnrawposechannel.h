#ifndef EAGL_FNRAWPOSECHANNEL_H
#define EAGL_FNRAWPOSECHANNEL_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/bonemask.h"
#include "eagl/fnanimwithmap.h"

namespace EAGLAnim {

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

// A raw pose can be evaluated over an interval or directly as a masked SQT pose.
class FnRawPoseChannel : public FnAnimWithMap {
public:
    FnRawPoseChannel() : mInterpolate(true) { mKind = AnimTypeId::RawPose; }
    virtual ~FnRawPoseChannel();
    static void operator delete(void* pointer, unsigned int size);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

private:
    bool mInterpolate;
};

} // namespace EAGLAnim

#endif
