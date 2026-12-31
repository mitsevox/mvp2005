#ifndef EAGL_ANIM_FNPOSEBLENDER_H
#define EAGL_ANIM_FNPOSEBLENDER_H

#include "eagl/anim/FnAnim.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

namespace EAGLAnim {

// Goes from one player to another over a stretch of time by mixing their poses. In progress: the
// members in mPad2C aren't known.
class FnPoseBlender : public FnAnim {
public:
    FnPoseBlender() {
        mSkeleton = 0;
        mToPose = 0;
        mFromPose = 0;
        mFillToPose = false;
        mAlignBone = -1;
        mFillFromPose = false;
        mKind = AnimTypeId::PoseBlend;
    }
    virtual ~FnPoseBlender();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    static void operator delete(void* pointer, unsigned int size);

    // Bones that are not in the mask are left alone.
    static void Blend(int boneCount, float weight, const float* from, const float* to,
                      float* output, const BoneMask* mask);

private:
    void AlignBone(float* pose, int index);

    Skeleton* mSkeleton;
    float* mFromPose;
    float* mToPose;
    FnAnim* mFrom;
    FnAnim* mTo;
    float mFromStart; // The player's own time 0.
    float mToStart;
    int mAlignBone;    // The bone of the second pose that mAlign moves. Negative for none.
    char mPad2C[0x14]; // Not used by the functions known so far.
    EAGL::Transform mAlign;
    float mBlendStart;
    float mBlendLength;
    float mBlendEnd;
    bool mFillFromPose; // Start from the skeleton's still pose, for tracks with only some bones.
    bool mFillToPose;
    char mPad94[0xC]; // Not used by the functions known so far.
};

} // namespace EAGLAnim

#endif
