#ifndef EAGL_ANIM_FNDELTAF3_H
#define EAGL_ANIM_FNDELTAF3_H

#include "eagl/anim/DeltaF3.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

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
