#ifndef EAGL_ANIM_FNRAWPOSECHANNEL_H
#define EAGL_ANIM_FNRAWPOSECHANNEL_H

#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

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
