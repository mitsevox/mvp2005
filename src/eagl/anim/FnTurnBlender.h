#ifndef EAGL_ANIM_FNTURNBLENDER_H
#define EAGL_ANIM_FNTURNBLENDER_H

#include "eagl/anim/FnAnim.h"
#include "eagl/anim/FnRunBlender.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

// Plays two neighbouring run blenders of a set at once, for example a slight and a sharp turn.
class FnTurnBlender : public FnAnim {
public:
    FnTurnBlender();
    virtual ~FnTurnBlender();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual bool EvalVel2D(float time, float* velocity);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void SetWeight(float weight);

private:
    bool BlendVel2D(float time0, float time1, float* velocity) const;
    void AlignCycleBeginEnd(int cycle);
    void AlignVel2D(float* velocity) const;
    bool ComputeStartFacing(float* facing) const;
    bool ComputeEndFacing(float* facing) const;
    void AlignRootQ(float* pose) const;
    float WrapTime(float time, float start, float end) const;
    int CountCycles(float time, float start, float end) const;

    FnRunBlender** mRunBlenders;
    FnRunBlender* mRuns[2]; // The two run blenders in use.
    float mWeight;          // How far from the first of the two to the second, 0 to 1.
    int mNumRunBlenders;
    int mRunIndex; // The first of the two in use, -100 before the first SetWeight.
    Skeleton* mSkeleton;
    float mStepLengths[2]; // The length of a step in each of the two, in frames.
    float mTimeOffsets[2]; // The time offset of each of the two.
    float mFrequency;      // Steps per frame of the blend.
    float mTime;
    float mTimeOffset; // Added to the time, so that a new weight doesn't make the feet jump.
    int mCycle;        // The cycle that mAlignQ is for.
    COORD4 mAlignQ;    // The turn collected over the cycles played so far.
    int mAlignReady;
};

} // namespace EAGLAnim

#endif
