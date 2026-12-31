#include "eagl/fnturnblender.h"
#include "eagl/animmath.h"
#include "eagl/animtypeid.h"
#include "eagl/bonemask.h"
#include "eagl/fnanim.h"
#include "eagl/fnposeblender.h"
#include "eagl/fnrunblender.h"
#include "eagl/memorypoolmanager.h"
#include "eagl/quatblend.h"
#include "eagl/scratchbuffer.h"

#include <math.h>
#include <stdio.h>

namespace EAGLAnim {

// The pose of the turn at this time: both run blenders at the same point of their stride, mixed
// by the weight, then turned by the turn of the cycles before.
bool FnTurnBlender::EvalSQT(float time, float* pose, const BoneMask*) {
    mTime = time;
    if (mRuns[0] == 0) {
        SetWeight(0.0f);
    }
    time += mTimeOffset;
    int cycle = CountCycles(time, 0.0f, 2.0f / mFrequency);
    float time0 = mFrequency * mStepLengths[0] * time;
    float time1 = mFrequency * mStepLengths[1] * time;
    time0 = WrapTime(time0, 0.0f, 2.0f * mStepLengths[0]) - mTimeOffsets[0];
    time1 = WrapTime(time1, 0.0f, 2.0f * mStepLengths[1]) - mTimeOffsets[1];
    mSkeleton->GetStillPose(pose, 0);
    if (!mRuns[0]->EvalSQT(time0, pose, 0)) {
        return false;
    }
    if (mWeight != 0.0f) {
        float* second = (float*)ScratchBuffer::GetScratchBuffer(1).mBuffer;
        mSkeleton->GetStillPose(second, 0);
        if (!mRuns[1]->EvalSQT(time1, second, 0)) {
            return false;
        }
        FnPoseBlender::Blend(mSkeleton->GetBoneCount(), mWeight, pose, second, pose, 0);
    }
    AlignCycleBeginEnd(cycle);
    AlignRootQ(pose);
    return true;
}

// Picks the two run blenders on either side of the weight. Its whole part is the index of the
// first, its fraction how much the second one counts. The time offset moves along, so that the
// feet stay where they are in the step.
void FnTurnBlender::SetWeight(float weight) {
    int index = (int)weight;
    if (index < 0) {
        index = 0;
    }
    if (index >= mNumRunBlenders - 1) {
        index = mNumRunBlenders - 2;
    }
    mWeight = weight - index;
    float oldFrequency;
    if (index == mRunIndex) {
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    } else {
        if (index == mRunIndex + 1) {
            mRuns[0] = mRuns[1];
            mRuns[1] = mRunBlenders[index + 1];
        } else if (index == mRunIndex - 1) {
            mRuns[1] = mRuns[0];
            mRuns[0] = mRunBlenders[index];
        } else {
            mRuns[0] = mRunBlenders[index];
            mRuns[1] = mRunBlenders[index + 1];
        }
        mRunIndex = index;
        FnRunBlender* run = mRunBlenders[mRunIndex];
        mStepLengths[0] = 1.0f / run->GetFrequency();
        mTimeOffsets[0] = run->GetTimeOffset();
        run = mRunBlenders[mRunIndex + 1];
        mStepLengths[1] = 1.0f / run->GetFrequency();
        mTimeOffsets[1] = run->GetTimeOffset();
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    }
}

// The ground speed of the turn at this time, turned by the turn of the cycles before. The numbers
// it prints are EA's.
bool FnTurnBlender::EvalVel2D(float time, float* velocity) {
    mTime = time;
    if (mRuns[0] == 0) {
        SetWeight(0.0f);
    }
    time += mTimeOffset;
    int cycle = CountCycles(time, 0.0f, 2.0f / mFrequency);
    printf("currTime: %g  offset: %g   cycle: %g\n", time, mTimeOffset, 1.0f / mFrequency);
    printf("offset0: %g  offset1: %g\n", mTimeOffsets[0], mTimeOffsets[1]);
    printf("cycle0: %g  cycle1: %g\n", mStepLengths[0], mStepLengths[1]);
    float time0 = mFrequency * mStepLengths[0] * time;
    float time1 = mFrequency * mStepLengths[1] * time;
    printf("before offset t0: %g  t1: %g\n", time0, time1);
    time0 = WrapTime(time0, 0.0f, 2.0f * mStepLengths[0]) - mTimeOffsets[0];
    time1 = WrapTime(time1, 0.0f, 2.0f * mStepLengths[1]) - mTimeOffsets[1];
    if (!BlendVel2D(time0, time1, velocity)) {
        return false;
    }
    AlignCycleBeginEnd(cycle);
    AlignVel2D(velocity);
    return true;
}

// Mixes the two ground speeds by the weight. The mix of two directions is shorter than the
// directions themselves, so its length is set to the mix of the two lengths.
bool FnTurnBlender::BlendVel2D(float time0, float time1, float* velocity) const {
    float first[2];
    float second[2];
    if (!mRuns[0]->EvalVel2D(time0, first)) {
        return false;
    }
    if (mWeight != 0.0f) {
        if (!mRuns[1]->EvalVel2D(time1, second)) {
            return false;
        }
        float firstWeight = 1.0f - mWeight;
        velocity[0] = mWeight * second[0] + firstWeight * first[0];
        velocity[1] = mWeight * second[1] + firstWeight * first[1];
        float speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
        if (speed != 0.0f) {
            float secondSpeed = sqrtf(second[0] * second[0] + second[1] * second[1]);
            float firstSpeed = sqrtf(first[0] * first[0] + first[1] * first[1]);
            float scale = (mWeight * secondSpeed + firstWeight * firstSpeed) / speed;
            velocity[0] *= scale;
            velocity[1] *= scale;
        }
    } else {
        velocity[0] = first[0];
        velocity[1] = first[1];
    }
    return true;
}

// Counts the turn alignments printed so far.
static int gTurnAlignCount = 0;

// The track of a cycle starts facing the same way every time, so when a cycle ends the way it
// turned the runner is added to mAlignQ, or taken off again when time runs backwards.
void FnTurnBlender::AlignCycleBeginEnd(int cycle) {
    if (mAlignReady == 0) {
        mCycle = -1;
        mAlignQ.x = 0.0f;
        mAlignQ.y = 0.0f;
        mAlignQ.z = 0.0f;
        mAlignQ.w = 1.0f;
        mAlignReady = 1;
    } else if (mCycle != cycle) {
        COORD4 turn;
        COORD4 sum;
        float start[2];
        float end[2];
        ComputeStartFacing(start);
        ComputeEndFacing(end);
        QuatFromFacings(start, end, turn);
        if (mCycle - 1 == cycle) {
            turn.y = -turn.y;
        }
        QuatMultiply(&mAlignQ, &turn, &sum);
        mAlignQ = sum;
        mCycle = cycle;
        printf("turn align[%d] Q: %g %g %g %g\n\n", gTurnAlignCount++, mAlignQ.x, mAlignQ.y,
               mAlignQ.z, mAlignQ.w);
    }
}

// Turns a ground speed by the turn of the cycles before.
void FnTurnBlender::AlignVel2D(float* velocity) const {
    COORD4 speed;
    COORD4 turned;
    speed.x = velocity[0];
    speed.y = 0.0f;
    speed.z = velocity[1];
    speed.w = 1.0f;
    QuatRotatePoint(mAlignQ, speed, turned);
    velocity[0] = turned.x;
    velocity[1] = turned.z;
}

// Which way the root faces when the blend starts, as a ground direction.
bool FnTurnBlender::ComputeStartFacing(float* facing) const {
    COORD4 first;
    COORD4 second;
    COORD4 root;
    mRuns[0]->ComputeStartRootQ(first);
    mRuns[1]->ComputeStartRootQ(second);
    QuatBlend(first, second, mWeight, root);
    COORD4 axis = {0.0f, 1.0f, 0.0f, 1.0f};
    COORD4 turned;
    QuatRotatePoint(root, axis, turned);
    facing[0] = turned.x;
    facing[1] = turned.z;
    printf("Facing: %g %g\n", facing[0], facing[1]);
    return true;
}

// Which way the root faces when the blend ends, as a ground direction.
bool FnTurnBlender::ComputeEndFacing(float* facing) const {
    COORD4 first;
    COORD4 second;
    COORD4 root;
    mRuns[0]->ComputeEndRootQ(first);
    mRuns[1]->ComputeEndRootQ(second);
    QuatBlend(first, second, mWeight, root);
    COORD4 axis = {0.0f, 1.0f, 0.0f, 1.0f};
    COORD4 turned;
    QuatRotatePoint(root, axis, turned);
    facing[0] = turned.x;
    facing[1] = turned.z;
    printf("Facing: %g %g\n", facing[0], facing[1]);
    return true;
}

// Starts with no runs and no turn collected.
FnTurnBlender::FnTurnBlender() {
    mRunBlenders = 0;
    mWeight = 0.0f;
    mNumRunBlenders = 0;
    mRunIndex = -100;
    mFrequency = 1.0f;
    mTime = 0.0f;
    mTimeOffset = 0.0f;
    mCycle = -100;
    mAlignReady = 0;
    mRuns[0] = 0;
    mRuns[1] = 0;
    mKind = AnimTypeId::TurnBlend;
}

// Gives back the shared pose memory and the list of run blenders. The run blenders themselves
// belong to someone else.
FnTurnBlender::~FnTurnBlender() {
    if (mNumRunBlenders != 0) {
        ScratchBuffer::GetScratchBuffer(1).FreeBuffer();
    }
    if (mRunBlenders != 0) {
        gMemoryPoolManager->FreeBlockAux(mRunBlenders);
    }
}

// Samples the complete blended turn pose at the interval endpoint.
void FnTurnBlender::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Turn blends leave the caller's phase value unchanged.
bool FnTurnBlender::EvalPhase(float, PhaseValue&) {
    return false;
}

// Counts root-motion cycles outside the active range of the turn blend.
int FnTurnBlender::CountCycles(float time, float start, float end) const {
    float duration = end - start;
    if (time < start) {
        time = start - time;
        return (int)(time / duration);
    }
    if (time >= end) {
        time -= end;
        return (int)(time / duration) + 1;
    }
    return 0;
}

// Turns the pose's root by the turn of the cycles before. The rotation follows the root's scale.
void FnTurnBlender::AlignRootQ(float* pose) const {
    COORD4 turned;
    QuatMultiply((COORD4*)&pose[4], &mAlignQ, &turned);
    *(COORD4*)&pose[4] = turned;
}

// Brings a time outside the range back into it, whole ranges at a time.
float FnTurnBlender::WrapTime(float time, float start, float end) const {
    float duration = end - start;
    float over;
    int cycles;
    if (time < start) {
        over = start - time;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return end - rest;
    } else if (time >= end) {
        over = time - end;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return start + rest;
    }
    return time;
}

} // namespace EAGLAnim
