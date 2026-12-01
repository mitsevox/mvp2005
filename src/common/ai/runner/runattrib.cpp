// runattrib.cpp: cRunAttrib, the random timing each baserunner rolls for a play.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runattrib.cpp" (the __FILE__ that
// RollValue, RollVariations and RollDelays pass to the random generator). Built inside
// runner_all.cpp (the runner folder is one unit). Its place there (the object's inner edges are
// open): from Reset at 0x80259E3C, the first function on cRunAttrib, after runnerai's forwarders
// into the runner's private object, to GetDelay at 0x8025A780; fn_8025A7C8 after it works on
// base positions, not on cRunAttrib. RollValue, RollVariations and RollDelays are not written in
// C yet (their asm stays linked).
#include "common/ai/runner/runattrib.h"

// Frames since the last update (1 at 60 Hz).
extern int gFrameStep;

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

// True while any runner still has a delay to wait out.
bool cRunAttrib::AnyDelayLeft() {
    for (int i = 0; i < 4; i++) {
        if (mDelay[i] > 0.0f)
            return true;
    }
    return false;
}

// The runner's index here: 0 for the batter-runner, 1..3 for the runners on base.
int cRunAttrib::RunnerIndex(cPlayer* runner) {
    return runner->mSlot - 9;
}

// Rolls new delays and values for team's runners, each half a second later than Roll's.
void cRunAttrib::RollLate(cTeam* team) {
    mTeam = team;
    RollDelays(0.5f);
    RollVariations(0.5f);
}

// Rolls new delays and values for team's runners.
void cRunAttrib::Roll(cTeam* team) {
    mTeam = team;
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
