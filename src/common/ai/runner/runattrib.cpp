// runattrib.cpp: cRunAttrib, the random timing each baserunner rolls for a play.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runattrib.cpp" (the __FILE__ that
// RollValue, RollVariations and RollDelays pass to the random generator). Built inside
// runner_all.cpp (the runner folder is one unit). Its place there (the object's inner edges are
// open): from Reset at 0x80259E3C, the first function on cRunAttrib, after runnerai's forwarders
// into the runner's private object, to GetDelay at 0x8025A780; fn_8025A7C8 after it works on
// base positions, not on cRunAttrib.
#include "common/ai/runner/runattrib.h"

// How likely a runner in each skill group is to get each of the four times.
static const float kWaitChances[4][4] = {
    { 0.6f, 0.3f, 0.1f, 0.0f },
    { 0.1f, 0.6f, 0.3f, 0.0f },
    { 0.0f, 0.3f, 0.6f, 0.1f },
    { 0.0f, 0.1f, 0.3f, 0.6f },
};
// Weights that sort runners into a skill group by their base running rating: 59, 79, 89 and 100
// hundredths of 0.64. They read like limits on the rating, but PickIndex adds them up, so few runners
// get past the second group.
static const float kSkillShares[4] = { 0.59f * 0.64f, 0.79f * 0.64f, 0.89f * 0.64f, 0.64f };

// Clears every runner's delay and values.
void cRunAttrib::Reset() {
    for (int i = 0; i < 4; i++) {
        mDelay[i] = 0.0f;
        for (int j = 0; j < 4; j++)
            mVariation[i][j] = 0.0f;
    }
}

cRunAttrib::cRunAttrib() {
    Reset();
}

cRunAttrib::~cRunAttrib() {
}

// One rolled value for a runner: kind 0 is the delay, 1 a fresh RollValue, 2 the runner's
// variation at index. Any other kind gives 0.
float cRunAttrib::GetValue(int kind, cPlayer* runner, int index) {
    float value = 0.0f;
    switch (kind) {
    case 0:
        value = GetDelay(runner);
        break;
    case 1:
        value = RollValue(runner);
        break;
    case 2:
        value = GetVariation(runner, index);
        break;
    }
    return value;
}

// Weighted choice: the first index whose running total of weights passes roll, or 0 when roll is
// past them all.
int cRunAttrib::PickIndex(float roll, const float* weights, int count) {
    float total = 0.0f;
    for (int i = 0; i < count; i++) {
        if (roll < weights[i] + total)
            return i;
        total += weights[i];
    }
    return 0;
}

// The runner's rolled value at index (0..3).
float cRunAttrib::GetVariation(cPlayer* runner, int index) {
    return mVariation[RunnerIndex(runner)][index];
}

// Rolls a time for the runner, from 0.03 to 0.12 seconds: shorter the better they run the bases.
// A left-handed pitcher costs them time, and so does one whose pickoff rating is 0.9 or better.
float cRunAttrib::RollValue(cPlayer* runner) {
    mScene = runner->mScene;
    float skill = runner->GetNormalized(PLAYERATTRIB_BASERUNNING);
    const float delays[4] = {0.12f, 0.09f, 0.06f, 0.03f};
    int group = PickIndex(skill, kSkillShares, 4);
#line 113 "/mvp2004/source/common/ai/runner/runattrib.cpp"
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (runner->mPitcherHand == 1)
        roll = MAX(roll - 0.05f, 0.0f);
    if (pitcher->GetPitcherNormalized(PITCHATTRIB_PICKOFF) >= 0.9f)
        roll = MAX(roll - 0.05f, 0.0f);
    return delays[PickIndex(roll, kWaitChances[group], 4)];
}

// Rolls the four values of every runner: up to 0.15 seconds early or late around base, smaller the
// better they run the bases.
void cRunAttrib::RollVariations(float base) {
    const float sizes[4] = {0.15f, 0.1f, 0.05f, 0.025f};
    for (int slot = 9; slot <= 12; slot++) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (!runner) {
            for (int i = 0; i < 4; i++)
                mVariation[slot - 9][i] = 0.0f;
        } else {
            for (int i = 0; i < 4; i++) {
                float skill = runner->GetNormalized(PLAYERATTRIB_BASERUNNING);
                int group = PickIndex(skill, kSkillShares, 4);
                float modifier = 0.0f;
#line 153
                float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
                roll += modifier;
                float variation = sizes[PickIndex(roll, kWaitChances[group], 4)];
#line 158
                if (mScene->mRandom->Random(100, __FILE__, __LINE__) < 50)
                    variation = -variation;
                mVariation[slot - 9][i] = variation + base;
            }
        }
    }
}

// True while any runner still has a delay to wait out.
bool cRunAttrib::AnyDelayLeft() {
    for (int i = 0; i < 4; i++) {
        if (mDelay[i] > 0.0f)
            return true;
    }
    return false;
}

// Rolls how long each runner on base waits before running on the hit, base seconds more than the
// roll. Better base runners tend to go sooner, and so does everyone with two out or a ball hit on the
// ground. A runner who is stealing doesn't wait, and one who is picked off waits half a second.
void cRunAttrib::RollDelays(float base) {
    const float delays[4] = {0.3f, 0.2f, 0.1f, 0.05f};
    for (int slot = 9; slot <= 12; slot++) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (!runner || runner->mSlot == 9 ||
            mScene->mUnk700->mRunnerAI->IsStealInProgress(runner)) {
            mDelay[slot - 9] = 0.0f;
        } else if (mScene->mUnk700->mRunnerAI->IsPickoff(runner)) {
            mDelay[slot - 9] = 0.5f;
            runner->mFloat614 = mDelay[slot - 9];
        } else {
            int group = PickIndex(runner->GetNormalized(PLAYERATTRIB_BASERUNNING), kSkillShares, 4);
            float modifier = 0.0f;
            if (mScene->mBackend->mGame.mState->mState.mOuts == 2)
                modifier += 0.05f;
            else
                modifier -= 0.05f;
            float azimuth, elevation, speed;
            mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
            if (elevation < 0.06981317698955536f)
                modifier += 0.05f;
            else
                modifier -= 0.05f;
#line 215
            float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
            roll += modifier;
            float delay = delays[PickIndex(roll, kWaitChances[group], 4)];
            mDelay[RunnerIndex(runner)] = delay + base;
        }
    }
}

// The runner's index here: 0 for the batter-runner, 1..3 for the runners on base.
int cRunAttrib::RunnerIndex(cPlayer* runner) {
    return runner->mSlot - 9;
}

// Rolls new delays and values for the scene's runners, each half a second later than Roll's.
void cRunAttrib::RollLate(cTPScene* scene) {
    mScene = scene;
    RollDelays(0.5f);
    RollVariations(0.5f);
}

// Rolls new delays and values for the scene's runners.
void cRunAttrib::Roll(cTPScene* scene) {
    mScene = scene;
    RollDelays(0.0f);
    RollVariations(0.0f);
}

// Counts every waiting runner's delay down by the frames since the last update, stopping at 0.
void cRunAttrib::Update() {
    for (int i = 0; i < 4; i++) {
        if (mDelay[i] > 0.0f)
            mDelay[i] = MAX(mDelay[i] - gFrameStep * (1.0f / 60.0f), 0.0f);
    }
}

// The runner's delay in seconds; 0 with no runner.
float cRunAttrib::GetDelay(cPlayer* runner) {
    return runner ? mDelay[RunnerIndex(runner)] : 0.0f;
}
