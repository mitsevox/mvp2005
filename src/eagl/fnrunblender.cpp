#include "eagl/fnrunblender.h"
#include "eagl/animmath.h"
#include "eagl/animtypeid.h"
#include "eagl/bonemask.h"
#include "eagl/fnanim.h"
#include "eagl/fnphasechan.h"
#include "eagl/fnposeblender.h"
#include "eagl/memorypoolmanager.h"
#include "eagl/quatblend.h"
#include "eagl/scratchbuffer.h"

#include <math.h>

namespace EAGLAnim {

// Gives back the players of the two runs in use, the shared pose memory and the lists of tracks.
FnRunBlender::~FnRunBlender() {
    if (mPoses[0] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mPoses[0]);
    }
    if (mPoses[1] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mPoses[1]);
    }
    if (mVelocities[0] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mVelocities[0]);
    }
    if (mVelocities[1] != 0) {
        gMemoryPoolManager->DeleteFnAnimAux(mVelocities[1]);
    }
    if (mNumRuns != 0) {
        ScratchBuffer::GetScratchBuffer(0).FreeBuffer();
    }
    if (mPoseMaps != 0) {
        gMemoryPoolManager->FreeBlockAux(mPoseMaps);
    }
    if (mPhaseTracks != 0) {
        gMemoryPoolManager->FreeBlockAux(mPhaseTracks);
    }
    if (mVelocityMaps != 0) {
        gMemoryPoolManager->FreeBlockAux(mVelocityMaps);
    }
    if (mUnk7C != 0) {
        gMemoryPoolManager->FreeBlockAux(mUnk7C);
    }
}

// The pose of the run at this time: both runs at the same point of their stride, mixed by the
// weight, then turned by the turn of the cycles before.
bool FnRunBlender::EvalSQT(float time, float* pose, const BoneMask*) {
    mTime = time;
    if (mPoses[0] == 0) {
        SetWeight(0.0f);
    }
    time += mTimeOffset;
    float time0 = mFrequency * mStepLengths[0] * time + mStartFrames[0];
    float time1 = mFrequency * mStepLengths[1] * time + mStartFrames[1];
    int cycle = CountCycles(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
    time0 = WrapTime(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
    time1 = WrapTime(time1, 0.0f, mPhaseTracks[mRunIndex + 1]->mNumFrames - 1);
    mSkeleton->GetStillPose(pose, 0);
    if (!mPoses[0]->EvalSQT(time0, pose, 0)) {
        return false;
    }
    if (mWeight != 0.0f) {
        float* second = (float*)ScratchBuffer::GetScratchBuffer(0).mBuffer;
        mSkeleton->GetStillPose(second, 0);
        if (!mPoses[1]->EvalSQT(time1, second, 0)) {
            return false;
        }
        FnPoseBlender::Blend(mSkeleton->GetBoneCount(), mWeight, pose, second, pose, 0);
    }
    AlignCycleBeginEnd(cycle);
    AlignRootQ(pose);
    return true;
}

// Picks the two runs on either side of the weight. Its whole part is the index of the first run,
// its fraction how much the second one counts. A run that stays in use keeps its players. The time
// offset moves along, so that the feet stay where they are in the step.
void FnRunBlender::SetWeight(float weight) {
    int index = (int)weight;
    if (index < 0) {
        index = 0;
    }
    if (index >= mNumRuns - 1) {
        index = mNumRuns - 2;
    }
    mWeight = weight - index;
    float oldFrequency;
    if (index == mRunIndex) {
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    } else {
        if (index == mRunIndex + 1) {
            gMemoryPoolManager->DeleteFnAnimAux(mPoses[0]);
            mPoses[0] = mPoses[1];
            mPoses[1] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index + 1]);
        } else if (index == mRunIndex - 1) {
            gMemoryPoolManager->DeleteFnAnimAux(mPoses[1]);
            mPoses[1] = mPoses[0];
            mPoses[0] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index]);
        } else {
            if (mPoses[0] != 0) {
                gMemoryPoolManager->DeleteFnAnimAux(mPoses[0]);
            }
            if (mPoses[1] != 0) {
                gMemoryPoolManager->DeleteFnAnimAux(mPoses[1]);
            }
            mPoses[0] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index]);
            mPoses[1] = gMemoryPoolManager->NewFnAnimAux(mPoseMaps[index + 1]);
        }
        if (mVelocityMaps != 0) {
            if (index == mRunIndex + 1) {
                gMemoryPoolManager->DeleteFnAnimAux(mVelocities[0]);
                mVelocities[0] = mVelocities[1];
                mVelocities[1] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index + 1]);
            } else if (index == mRunIndex - 1) {
                gMemoryPoolManager->DeleteFnAnimAux(mVelocities[1]);
                mVelocities[1] = mVelocities[0];
                mVelocities[0] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index]);
            } else {
                if (mVelocities[0] != 0) {
                    gMemoryPoolManager->DeleteFnAnimAux(mVelocities[0]);
                }
                if (mVelocities[1] != 0) {
                    gMemoryPoolManager->DeleteFnAnimAux(mVelocities[1]);
                }
                mVelocities[0] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index]);
                mVelocities[1] = gMemoryPoolManager->NewFnAnimAux(mVelocityMaps[index + 1]);
            }
        }
        if (mPhaseTracks[index]->mFlags & 1) {
            mStartFrames[0] = mPhaseTracks[index]->mStartFrame;
        } else {
            mStartFrames[0] = mPhaseTracks[index]->mStartFrame + mPhaseTracks[index]->mStepLengths[0];
        }
        mStartFrames[1] = mPhaseTracks[index + 1]->mStartFrame;
        if ((mPhaseTracks[index + 1]->mFlags & 1) == 0) {
            mStartFrames[1] += mPhaseTracks[index + 1]->mStepLengths[0];
        }
        mRunIndex = index;
        mStepLengths[0] =
            (mPhaseTracks[index]->mStepLengths[0] + mPhaseTracks[index]->mStepLengths[1]) * 0.5f;
        mStepLengths[1] = (mPhaseTracks[index + 1]->mStepLengths[0] +
                           mPhaseTracks[index + 1]->mStepLengths[1]) *
                          0.5f;
        oldFrequency = mFrequency;
        mFrequency = mWeight / mStepLengths[1] + (1.0f - mWeight) / mStepLengths[0];
        mTimeOffset = oldFrequency / mFrequency * (mTime + mTimeOffset) - mTime;
    }
}

// The ground speed of the run at this time, turned by the turn of the cycles before. Fails when
// the set has no speed tracks.
bool FnRunBlender::EvalVel2D(float time, float* velocity) {
    mTime = time;
    if (mVelocityMaps != 0) {
        if (mVelocities[0] == 0) {
            SetWeight(0.0f);
        }
        time += mTimeOffset;
        float time0 = mFrequency * mStepLengths[0] * time + mStartFrames[0];
        float time1 = mFrequency * mStepLengths[1] * time + mStartFrames[1];
        int cycle = ::EAGLAnim::CountCycles(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
        time0 = ::EAGLAnim::WrapTime(time0, 0.0f, mPhaseTracks[mRunIndex]->mNumFrames - 1);
        time1 = ::EAGLAnim::WrapTime(time1, 0.0f, mPhaseTracks[mRunIndex + 1]->mNumFrames - 1);
        if (!BlendVel2D(time0, time1, velocity)) {
            return false;
        }
        AlignCycleBeginEnd(cycle);
        AlignVel2D(velocity);
        return true;
    }
    return false;
}

// Finds the time at which the run reaches a point of the stride, going the same way as the input.
// When it never does, the closest whole frame is the answer.
bool FnRunBlender::FindMatchTime(const MatchPhaseInput& input, float& time) const {
    int step = 1;
    float target = input.mPhase;
    float direction = input.mDirection;
    PhaseValue phase;
    int numFrames =
        (int)(2.0f * (mStepLengths[0] + mWeight * (mStepLengths[1] - mStepLengths[0])));
    // FAKEMATCH: nothing reads the step as a time.
    float stepTime = step;
    if (input.mMaxTime > 0.0f && input.mMaxTime < numFrames) {
        numFrames = (int)input.mMaxTime + 1;
    }
    ((FnRunBlender*)this)->EvalPhase(0.0f, phase);
    float last = phase.mValue;
    float best = target - last;
    if (best < 0.0f) {
        best = -best;
    }
    int bestFrame = 0;
    for (int i = step; i < numFrames; i += step) {
        ((FnRunBlender*)this)->EvalPhase(i, phase);
        float current = phase.mValue;
        if (last <= target && target <= current && (current - last) * direction >= 0.0f) {
            if (current - last != 0.0f) {
                time = ((target - last) / (current - last) + (i - 1)) * step;
            } else {
                time = (i - 1 + 0.5f) * step;
            }
            return true;
        }
        float difference = target - phase.mValue;
        if (difference < 0.0f) {
            difference = -difference;
        }
        if (difference < best) {
            best = difference;
            bestFrame = i;
        }
        last = current;
    }
    time = bestFrame;
    return true;
}

// The track of a cycle starts facing the same way every time, so when a cycle ends the way it
// turned the runner is added to mAlignQ, or taken off again when time runs backwards.
void FnRunBlender::AlignCycleBeginEnd(int cycle) {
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
        BlendFacing(0.0f, 0.0f, start);
        BlendFacing(mPhaseTracks[mRunIndex]->mNumFrames - 1,
                    mPhaseTracks[mRunIndex + 1]->mNumFrames - 1, end);
        QuatFromFacings(start, end, turn);
        if (mCycle - 1 == cycle) {
            turn.y = -turn.y;
        }
        QuatMultiply(&mAlignQ, &turn, &sum);
        mAlignQ = sum;
        mCycle = cycle;
    }
}

// Turns a ground speed by the turn of the cycles before.
void FnRunBlender::AlignVel2D(float* velocity) const {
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

// Mixes the two ground speeds by the weight. The mix of two directions is shorter than the
// directions themselves, so its length is set to the mix of the two lengths.
bool FnRunBlender::BlendVel2D(float time0, float time1, float* velocity) const {
    float first[2];
    float second[2];
    if (!mVelocities[0]->EvalVel2D(time0, first)) {
        return false;
    }
    if (mWeight != 0.0f) {
        if (!mVelocities[1]->EvalVel2D(time1, second)) {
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

// Which way the root faces at these times of the two runs, as a ground direction.
bool FnRunBlender::BlendFacing(float time0, float time1, float* facing) const {
    float* pose = (float*)ScratchBuffer::GetScratchBuffer(0).mBuffer;
    if (!mPoses[0]->EvalSQT(time0, pose, 0)) {
        return false;
    }
    COORD4 first = *(COORD4*)&pose[4];
    COORD4 second;
    COORD4 root;
    if (mWeight != 0.0f) {
        mSkeleton->GetStillPose(pose, 0);
        if (!mPoses[1]->EvalSQT(time1, pose, 0)) {
            return false;
        }
        second = *(COORD4*)&pose[4];
        QuatBlend(first, second, mWeight, root);
    } else {
        root = first;
    }
    COORD4 axis = {0.0f, 1.0f, 0.0f, 1.0f};
    COORD4 turned;
    QuatRotatePoint(root, axis, turned);
    facing[0] = turned.x;
    facing[1] = turned.z;
    return true;
}

// The rotation of the root at these times of the two runs. When a run has no pose the result is
// left alone.
void FnRunBlender::ComputeRootQ(float time0, float time1, COORD4& root) const {
    float* pose = (float*)ScratchBuffer::GetScratchBuffer(0).mBuffer;
    if (!mPoses[0]->EvalSQT(time0, pose, 0)) {
        return;
    }
    COORD4 first = *(COORD4*)&pose[4];
    if (mWeight != 0.0f) {
        mSkeleton->GetStillPose(pose, 0);
        if (!mPoses[1]->EvalSQT(time1, pose, 0)) {
            return;
        }
        COORD4 second = *(COORD4*)&pose[4];
        QuatBlend(first, second, mWeight, root);
    } else {
        root = first;
    }
}

// Starts with no runs and no turn collected.
FnRunBlender::FnRunBlender() {
    mPoseMaps = 0;
    mPhaseTracks = 0;
    mVelocityMaps = 0;
    mWeight = 0.0f;
    mNumRuns = 0;
    mRunIndex = -100;
    mFrequency = 1.0f;
    mTime = 0.0f;
    mTimeOffset = 0.0f;
    mCycle = -100;
    mAlignReady = 0;
    mUnk7C = 0;
    mPoses[0] = 0;
    mPoses[1] = 0;
    mVelocities[0] = 0;
    mVelocities[1] = 0;
    mKind = AnimTypeId::RunBlend;
}

// Samples the complete blended run pose at the interval endpoint.
void FnRunBlender::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Brings a time outside the range back into it, whole ranges at a time.
float FnRunBlender::WrapTime(float time, float start, float end) const {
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

// Counts root-motion cycles outside the active range of the run blend.
int FnRunBlender::CountCycles(float time, float start, float end) const {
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

// Run blends leave the caller's phase value unchanged.
bool FnRunBlender::EvalPhase(float, PhaseValue&) {
    return false;
}

// Turns the pose's root by the turn of the cycles before. The rotation follows the root's scale.
void FnRunBlender::AlignRootQ(float* pose) const {
    COORD4 turned;
    QuatMultiply((COORD4*)&pose[4], &mAlignQ, &turned);
    *(COORD4*)&pose[4] = turned;
}

// How many steps the blended run takes in a frame.
float FnRunBlender::GetFrequency() const {
    return mFrequency;
}

// Samples the root rotation at the start of the run blend.
void FnRunBlender::ComputeStartRootQ(COORD4& root) const {
    ComputeRootQ(0.0f, 0.0f, root);
}

// Samples the root rotation at the final frame of each selected track.
void FnRunBlender::ComputeEndRootQ(COORD4& root) const {
    const PhaseChannel* first = mPhaseTracks[mRunIndex];
    const PhaseChannel* second = mPhaseTracks[mRunIndex + 1];
    ComputeRootQ(first->mNumFrames - 1, second->mNumFrames - 1, root);
}

} // namespace EAGLAnim
