#ifndef EAGL_ANIM_FNDELTAF1_H
#define EAGL_ANIM_FNDELTAF1_H

#include "eagl/anim/DeltaF1.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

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
