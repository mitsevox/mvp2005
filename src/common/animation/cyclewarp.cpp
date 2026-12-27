// cCycleTimeWarp is the timing warp named by the tuning table. The candidate source path is
// inferred within the existing animation unity object.
#include "common/animation/cyclewarp.h"
#include "common/animation/chooser.h"

const char* cCycleTimeWarp::sName = "cCycleTimeWarp";

// Enables cycle-time adjustment for a new timing warp.
cCycleTimeWarp::cCycleTimeWarp() : cAnimationWarp(0x395EE741) {
    mEnabled = true;
}

// Makes cycle-time adjustment optional in the tuning data.
void cCycleTimeWarp::Register() {
    AddBool("enabled", &mEnabled, 0, 0);
}

// Tears down the cycle-time tuning record.
cCycleTimeWarp::~cCycleTimeWarp() {
}

// Moves all the animations on by the same share of a cycle, the average of what each would have
// moved by itself, so that they stay in step.
void cCycleTimeWarp::AdjustTime(cWarpPlayback* playback, cChoice* choice, cChooseContext*) {
    float scale = 0.0f;
    if (mEnabled) {
        int count = choice->mAssetCount;
        for (int i = 0; i < count; i++)
            scale += playback[i].mWeight;
        if (scale != 0.0f) {
            float advance = 0.0f;
            // From the sum of the shares to what makes them add up to one.
            scale = 1.0f / scale;
            for (int i = 0; i < count; i++)
                advance += (playback[i].mFraction - playback[i].mLastFraction) * scale
                           * playback[i].mWeight;
            for (int i = 0; i < count; i++)
                playback[i].mFraction = playback[i].mLastFraction + advance;
        }
    }
}

// Builds a fresh cycle-time warp on the game's main heap.
cTunables* cCycleTimeWarp::Create() {
    return new (cMemHeap::sMain) cCycleTimeWarp;
}
