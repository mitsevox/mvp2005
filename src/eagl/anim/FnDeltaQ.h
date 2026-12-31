#ifndef EAGL_ANIM_FNDELTAQ_H
#define EAGL_ANIM_FNDELTAQ_H

#include "eagl/anim/DeltaQ.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// Plays a track of rotations stored as steps. It keeps the rotations of the last key only.
class FnDeltaQ : public FnAnimWithMap {
public:
    FnDeltaQ();
    virtual ~FnDeltaQ();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    virtual bool EvalSQTMasked(float time, const BoneMask* mask, float* pose);

    void InitBuffersAsRequired();

    DeltaQRange* mRanges;
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mRotations;
    unsigned char* mConstBones;
    DeltaQPhysical* mConstRotations;
};

} // namespace EAGLAnim

#endif
