#ifndef EAGL_ANIM_FNRUNBLENDER_H
#define EAGL_ANIM_FNRUNBLENDER_H

#include "eagl/anim/FnAnim.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

#include "realcore/realmath.h"

namespace EAGLAnim {

class AnimMemoryMap;

// Plays two neighbouring runs of a set at once, for example a jog and a sprint. The weight picks
// the two runs and how much each counts, their strides are kept in step, and the direction the
// runner faces carries on from one stride to the next.
class FnRunBlender : public FnAnim {
public:
    FnRunBlender();
    virtual ~FnRunBlender();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool FindMatchTime(const MatchPhaseInput& input, float& time) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual bool EvalVel2D(float time, float* velocity);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void SetWeight(float weight);
    float GetFrequency() const;
    float GetTimeOffset() const { return mTimeOffset; }
    void ComputeStartRootQ(COORD4& root) const;
    void ComputeEndRootQ(COORD4& root) const;

private:
    bool BlendVel2D(float time0, float time1, float* velocity) const;
    void AlignCycleBeginEnd(int cycle);
    bool BlendFacing(float time0, float time1, float* facing) const;
    void ComputeRootQ(float time0, float time1, COORD4& root) const;
    float WrapTime(float time, float start, float end) const;
    int CountCycles(float time, float start, float end) const;
    void AlignRootQ(float* pose) const;
    void AlignVel2D(float* velocity) const;

    AnimMemoryMap** mPoseMaps;     // One pose track for each run.
    PhaseChannel** mPhaseTracks;   // One stride track for each run.
    AnimMemoryMap** mVelocityMaps; // One ground speed track for each run, or none at all.
    FnAnim* mPoses[2];             // The players of the two runs in use.
    FnAnim* mVelocities[2];
    float mWeight; // How far from the first of the two runs to the second, 0 to 1.
    int mNumRuns;
    int mRunIndex; // The first of the two runs in use, -100 before the first SetWeight.
    Skeleton* mSkeleton;
    float mStartFrames[2]; // Where the counted strides start in each run.
    float mStepLengths[2]; // The average length of a step in each run, in frames.
    float mFrequency;      // Steps per frame of the blend.
    float mTime;
    float mTimeOffset; // Added to the time, so that a new weight doesn't make the feet jump.
    int mCycle;        // The cycle that mAlignQ is for.
    COORD4 mAlignQ;    // The turn collected over the cycles played so far.
    int mAlignReady;
    char mPad6C[0x10]; // Not used by the functions known so far.
    void* mUnk7C;      // A pool block of its own, released with the player.
};

} // namespace EAGLAnim

#endif
