// cGeneralRotationWarp, cSetPosRotWarp and cFudgePosRotWarp are named by their tuning tables.
// The candidate source path is inferred within the existing animation unity object.
#include "common/animation/rotationwarp.h"
#include "common/animation/chooser.h"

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

// Looks the player up and leaves them as they are.
void cGeneralRotationWarp::Apply(cWarpPlayback*, cChoice*, cChooseContext* context, cWarpObject*) {
    context->GetPlayer();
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

// Puts the player at the place and the heading set for them, when the animation starts or starts over.
void cSetPosRotWarp::Apply(cWarpPlayback* playback, cChoice* choice, cChooseContext* context,
                           cWarpObject*) {
    int count = choice->mAssetCount;
    if (playback->mFraction < playback->mLastFraction || playback->mLastFraction == 0.0f
        || count == 0) {
        cPlayer* player = context->GetPlayer();
        if (mSetPosition) {
            player->SetPosition(player->GetVec320());
        }
        if (mSetDirection) {
            player->Unk80244858(player->GetVec32C().y);
        }
    }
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

// Fits the animations just chosen to the point the player is asked to reach.
void cFudgePosRotWarp::Begin(cChoice* choice, cChooseContext* context) {
    cPlayer* player = context->GetPlayer();
    COORD3 target = player->GetPos93C();
    COORD3 position = player->mPosition;
    cAnimationNode* node = player->mNodes618[0];
    unsigned int kind = node->mKindId;
    Fit(target, choice, player, node->GetHeading(), 1, kind, position);
}

// The same for a plan: fits its animations to the point it is to reach.
void cFudgePosRotWarp::SetTarget(cChooseContext* context, cChooseTarget* target) {
    COORD3 position = target->GetPosition();
    float heading = target->GetHeading();
    cPlayer* player = context->GetPlayer();
    Fit(target->mPositionA4, &target->mChoice, player, heading, 0, target->mKindId, position);
}

// Builds a fresh event-driven warp on the game's main heap.
cTunables* cFudgePosRotWarp::Create() {
    return new (gMainHeap) cFudgePosRotWarp;
}
