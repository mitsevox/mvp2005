// cGeneralRotationWarp, cSetPosRotWarp and cFudgePosRotWarp are named by their tuning tables.
// The candidate source path is inferred within the existing animation unity object.
#include "common/animation/rotationwarp.h"

// Starts the heading adjustment at zero.
cGeneralRotationWarp::cGeneralRotationWarp() : cAnimationWarp(sTypeId) {
    mDirection = 0.0f;
}

// Tears down the direction tuning record.
cGeneralRotationWarp::~cGeneralRotationWarp() {
}

// Exposes the heading adjustment to the tuning system.
void cGeneralRotationWarp::Register() {
    AddFloat("Direction", &mDirection, "-6.29,6.29,3", 0);
}

// Builds a fresh heading warp on the game's main heap.
cTunables* cGeneralRotationWarp::Create() {
    return new (gMainHeap) cGeneralRotationWarp;
}

// Leaves the player's position and heading alone until either adjustment is enabled.
cSetPosRotWarp::cSetPosRotWarp() : cAnimationWarp(sTypeId) {
    mSetDirection = false;
    mSetPosition = false;
}

// Tears down the saved-placement tuning record.
cSetPosRotWarp::~cSetPosRotWarp() {
}

// Makes the saved heading and position independent options in the tuning data.
void cSetPosRotWarp::Register() {
    AddBool("SetDir", &mSetDirection, 0, 0);
    AddBool("SetPos", &mSetPosition, 0, 0);
}

// Builds a fresh saved-placement warp on the game's main heap.
cTunables* cSetPosRotWarp::Create() {
    return new (gMainHeap) cSetPosRotWarp;
}

// Registers this kind of event-driven warp with the tuning system.
cFudgePosRotWarp::cFudgePosRotWarp() : cAnimationWarp(0x1B26D314) {
}

// Tears down the motion event tuning record.
cFudgePosRotWarp::~cFudgePosRotWarp() {
}

// Registers which events start, end and enter the warp and which event carries its target.
void cFudgePosRotWarp::Register() {
    AddHashEnum("Start", &mStart, "_start_time_event_,Start,cReleaseBall,cCatchBall,cTouchBase,cBeginWarp");
    AddHashEnum("End", &mEnd, "_end_time_event_,End,cReleaseBall,cCatchBall,cTouchBase,cEndWarp");
    AddHashEnum("Enter", &mEnter, "_enter_event_,Start,cBlend1,cBlend2,cBlend3,cBeginWarp");
    AddHashEnum("Target", &mTarget, "_target_event_,End,cReleaseBall,cCatchBall,cTouchBase,cEndWarp");
}

// Builds a fresh event-driven warp on the game's main heap.
cTunables* cFudgePosRotWarp::Create() {
    return new (gMainHeap) cFudgePosRotWarp;
}
