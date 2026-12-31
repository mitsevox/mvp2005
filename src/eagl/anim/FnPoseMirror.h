#ifndef EAGL_ANIM_FNPOSEMIRROR_H
#define EAGL_ANIM_FNPOSEMIRROR_H

#include "eagl/anim/FnAnim.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

namespace EAGLAnim {

// Plays another player's pose with the left and right sides swapped.
class FnPoseMirror : public FnAnim {
public:
    FnPoseMirror() : mPlayer(0), mSkeleton(0), mKeepRoot(false), mMirror(true) {
        mKind = AnimTypeId::PoseMirror;
    }
    virtual ~FnPoseMirror() {}
    virtual void Eval(float previousTime, float time, float* values) {
        if (mMirror) {
            mPlayer->Eval(previousTime, time, mPose);
            mSkeleton->MirrorPose(mPose, values, mKeepRoot, 0);
        } else {
            mPlayer->Eval(previousTime, time, values);
        }
    }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask) {
        bool played;
        if (mMirror) {
            played = mPlayer->EvalSQT(time, mPose, mask);
            if (played) {
                mSkeleton->MirrorPose(mPose, pose, mKeepRoot, mask);
            }
        } else {
            played = mPlayer->EvalSQT(time, pose, mask);
        }
        return played;
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    FnAnim* mPlayer;
    Skeleton* mSkeleton;
    float* mPose; // Room for the pose before it is mirrored.
    bool mKeepRoot;
    bool mMirror;
};

} // namespace EAGLAnim

#endif
