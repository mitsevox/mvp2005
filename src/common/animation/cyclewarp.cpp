// cCycleTimeWarp is the timing warp named by the tuning table. The candidate source path is
// inferred within the existing animation unity object.
#include "common/animation/cyclewarp.h"

// Enables cycle-time adjustment for a new timing warp.
cCycleTimeWarp::cCycleTimeWarp() : cAnimationWarp(0x395EE741) {
    mEnabled = true;
}

// Tears down the cycle-time tuning record.
cCycleTimeWarp::~cCycleTimeWarp() {
}

// Makes cycle-time adjustment optional in the tuning data.
void cCycleTimeWarp::Register() {
    AddBool("enabled", &mEnabled, 0, 0);
}

// Builds a fresh cycle-time warp on the game's main heap.
cTunables* cCycleTimeWarp::Create() {
    return new (gMainHeap) cCycleTimeWarp;
}
