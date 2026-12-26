// userpickupballgoal.cpp: a fielder who goes for the ball and picks it up. Its name is EA's: the
// path is in the game as this file's __FILE__. The random calls' __LINE__ values are EA's, set with
// #line.
#include "common/animation/userpickupballgoal.h"

#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/animationmarkers.h"
#include "common/animation/animationsettings.h"
#include "common/animation/chooser.h"
#include "common/camera/camerasettings.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/input/controllers.h"
#include <math.h>
#include <string.h>

extern "C" cTPScene* GetMovementRequestScene(cMovementRequest* request);
void SetAnimationQuery(int asking);
extern const COORD3 gNoCoords;

extern unsigned int lbl_806242B0;   // the events of an animation's start, its end and its exit
extern unsigned int lbl_806242B4;
extern unsigned int lbl_806242B8;
extern unsigned int lbl_806EF9D4;   // the animation picked while SetAnimationQuery is on
extern bool gBobbleHitBallActive;
extern bool gDropHitBallActive;
// 1 when the ball is to be fielded by the wall, else 0. RumbleForPlay, which looks only at 0, is to
// make it 2, but never gets that far.
extern int gWallPlay;

// 1 to go back to the way a user's fielder ran and turned before; on the debug menu.
bool gDisableNewUserControlLocomotion = false;

// How close the fielder must be for the game's help, in feet, and closer than that to start it.
float gFlyBallHelpFeet = 5.5f;
float gFlyBallHelpFeetOn = 7.5f;
float gWallHelpFeet = 10.0f;
float gWallHelpFeetOn = 16.0f;
float gUnk8061E7B8 = 4.0f;          // nothing reads this one
// The help with a ground ball: how far ahead it looks, in seconds, how close the ball must pass, in
// feet, how much further once it is on, and how high the ball may be.
float gGroundRunHelpTime = 2.0f;
float gGroundHelpTime = 1.8f;
float gGroundHelpFeet = 7.0f;
float gGroundRunHelpFeet = 20.0f;
float gGroundHelpExtraFeet = 1.0f;
float gGroundHelpHeight = 10.0f;
// The speeds of the moves that face home plate, and of the others, in inches a second.
float gFaceHomeSpeed = 110.0f;
float gFaceSpeed = 120.0f;
int gStopFrames = 2;                // how long the stick rests before the fielder stops
// Nothing reads these seven. The first three are 18, 10 and a tenth of a mile an hour, in inches a
// second.
float gUnk8061E7E0 = 18.0f * 17.6f;
float gUnk8061E7E4 = 10.0f * 17.6f;
float gUnk8061E7E8 = 0.1f * 17.6f;
float gUnk8061E7EC = 15.0f;
float gUnk8061E7F0 = 720.0f;
float gUnk8061E7F4 = 0.0f;
float gUnk8061E7F8 = 720.0f;
// 1 to have every ball that is picked up bobbled or dropped, or none.
int gAlwaysBobblePickup = 0;
int gAlwaysDropPickup = 0;
int gNeverBobblePickup = 0;
int gNeverDropPickup = 0;
// The rating from which a fielder always dives at a ball that is too hot, and the one up to which
// they never do.
float gSureDiveRating = 0.9f;
float gNoDiveRating = 0.4f;
// The names of the directions of kStrafes. Nothing reads them.
const char* gStrafeNames[] = {
    "180L", "135L", "90L", "45L", "FWD", "45R", "90R", "135R", "180R"
};
float gBobbleSpeed = 55.0f;         // miles an hour: a slower ball is not bobbled
float gWallPlayRumble = 1.0f;       // how hard the controller is to shake then
// How much a strafe's animation may be slowed down and sped up.
float gMinStrafeRate = 0.5f;
float gMaxStrafeRate = 2.0f;
float gFullLeanTurn = 3.1415927f / 2.0f;    // the turn that a runner leans into all the way
float gFullSlowTurn = 3.1415927f / 4.0f;    // the turn that slows a runner down the most
// The ball a standing fielder waits for: it passes this near, and not this near once they have
// run on, between these times.
float gWaitReach = 60.0f;
float gWaitMiss = 48.0f;
float gWaitFrom = 0.0f;
float gWaitTo = 0.75f;
float gGroundHelpLater = 0.15f;     // how far past the first time the ball's path is measured
// The parts of the full speed at which a fielder runs out from under the ball.
float gLeaveBallSpeed = 0.9f;
float gLeaveBallFullSpeed = 0.99f;

// The strafes, by the direction of the ball from the way the fielder runs: from half a turn to the
// left, in steps of 45 degrees, to half a turn to the right.
static const unsigned int kStrafes[9] = {
    0x70D3F830, 0x226233BB, 0xBE466D2B, 0xB2F71C8B, 0x70D459D8,
    0x1249759E, 0x8782DA3E, 0x6F1772CE, 0x70D3F830
};

// Clears what the last use of the goal left.
void cUserPickupBallGoal::Reset()
{
    mEvent = 2;
    mPickupKind = 2;
    mMode = PICKUP_NONE;
    mRunner = 0;
    mHasRunSpeedScale = false;
    mPickupTime = -1.0f;
    mUnkFlag28 = false;
    mHasEventTimes = false;
    mIsStrafing = false;
    mUnk94 = 0.0f;
    mChaseSpeed = 0.0f;
    mFallTime = -1.0f;
    mWallTime = -1.0f;
    mHasHeading = false;
    mHasFacingHeading = false;
    mLowWallTime = -1.0f;
    mGroundTime = -1.0f;
    mStickTime = 0.0f;
    mStickWait = 0.0f;
    mStickPickup = false;
    mStickStarted = false;
    mTurnStarted = false;
    mFieldingPoint = gZeroCoord3;
    mFieldingTime = -1.0f;
    mHasFieldingPoint = false;
    mMeetingPoint = gZeroCoord3;
    mHasMeetingPoint = false;
    mStopFrames = -1;
    mHasRun = false;
    mBaseCorner = gNoCoords;
    mMayFinishTurn = true;
    mLastRunHeading = 0.0f;
    mStillTime = -1.0f;
    mStaysUnderBall = false;
    mBase = -1;
    mHelp = HELP_NONE;
}

// Steers the fielder. A nearly zero direction leaves the way they face to the goal.
cUserPickupBallGoal* cUserPickupBallGoal::SetHeading(const COORD3& direction)
{
    if (direction.x * direction.x + direction.y * direction.y +
        direction.z * direction.z < 0.01f) {
        mHasHeading = false;
    } else {
        float heading = atan2f(direction.x, direction.z);
        mHeading = heading;
        mHasHeading = true;
    }
    return this;
}

// Sets how fast the fielder runs, as a part of their full speed.
cUserPickupBallGoal* cUserPickupBallGoal::SetRunSpeedScale(float scale)
{
    mRunSpeedScale = scale;
    mHasRunSpeedScale = true;
    return this;
}

// Names the runner to tag once the fielder has the ball.
void cUserPickupBallGoal::SetRunner(cPlayer* runner)
{
    mRunner = runner;
}

// Asks for the leap or the dive that the right stick points to.
cUserPickupBallGoal* cUserPickupBallGoal::SetStickPickup(bool asked)
{
    mStickPickup = asked;
    return this;
}

// Whether a fielder dives at a ball that is too hot to pick up standing: there must be room for it,
// and the better they field, the more often they do.
bool cUserPickupBallGoal::RollFastDive(cPlayer* player)
{
    if (!player)
        return false;
    if (player->CanDive(1, 0, 0, 0)) {
        const float chance = RangePosition(gNoDiveRating, player->mFielding, gSureDiveRating);
#line 515 "C:/mvp2004/source/common/animation/goals/userpickupballgoal.cpp"
        return player->mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance;
    }
    return false;
}

// Works at the goal for one frame: brings what is known of the ball's path up to date, then moves
// the fielder in the mode they are in. When that changes the mode, most of the new ones are worked
// at in the same frame; the turn, the pickup, the leap, the tag and the base wait for the next.
int cUserPickupBallGoal::Update(cPlayer* player)
{
    if (!player)
        return 1;
    cTPScene* scene = player->mScene;
    cBallActor* ball = scene->mBall;
    const float time = scene->GetFrameTime();
    const float speed = GetRunSpeed(player);
    if (ball->mAction == BALL_HIT) {
        float wallTime = -1.0f;
        const float clearedTime = ball->GetWallClearedTime();
        const float hitTime = ball->GetFirstWallTime();
        if (clearedTime > 0.0f && hitTime > 0.0f) {
            wallTime = MIN(clearedTime, hitTime);
        } else {
            if (clearedTime > 0.0f)
                wallTime = clearedTime;
            if (hitTime > 0.0f)
                wallTime = hitTime;
        }
        if (mWallTime < 0.0f && wallTime > 0.0f) {
            const float left = wallTime - ball->mFlightTime;
            mWallTime = left + time + 3.0f * (1.0f / 60.0f);
        }
        if (mFallTime < 0.0f && ball->GetPeakHeight() > 252.0f) {
            const float groundTime = ball->GetFirstGroundTime();
            if (groundTime > 0.0f) {
                float inPlay = 1.0f;
                if (wallTime > 0.0f) {
                    const float left = wallTime - ball->mFlightTime;
                    COORD3 wallPoint = ball->GetPositionAfter(left);
                    FindFieldingPoint(scene, ball);
                    if (FlatDistanceSquared(wallPoint, mFieldingPoint) < 60.0f * 60.0f)
                        inPlay = 0.0f;
                }
                if (inPlay != 0.0f) {
                    const float fallTime = ball->GetFallBelowTenFeetTime();
                    if (groundTime > fallTime && groundTime < fallTime + 1.0f) {
                        const float left = fallTime - ball->mFlightTime;
                        COORD3 velocity = ball->GetVelocityAfter(left);
                        if (velocity.y * velocity.y > GroundLengthSquared(velocity) * 0.333f)
                            mFallTime = left + time;
                    }
                }
            }
        }
        if (mLowWallTime < 0.0f && ball->GetPeakHeight() < 180.0f) {
            const float lowHitTime = ball->GetFirstWallTime();
            if (lowHitTime > 0.0f)
                mLowWallTime = lowHitTime - ball->mFlightTime + time;
            else
                mLowWallTime = ball->GetRemainingTime() + time;
        }
        if (mGroundTime < 0.0f) {
            const float groundTime = ball->GetFirstGroundTime();
            if (groundTime > 0.0f)
                mGroundTime = groundTime - ball->mFlightTime + time;
            else
                mGroundTime = ball->GetRemainingTime() + time;
        }
    }
    mHelp = GetHelp(player);
    if (mMode == PICKUP_NONE)
        mMode = ChooseMode(player, player->GetSpeed(), PICKUP_STAND);
    int mode = PICKUP_STAND;
    if (speed < player->GetWalkSpeed())
        mHasHeading = false;
    if (!IsAnimationCode9Or11(player, 0))
        mStillTime = time;
    if (mUnk0C <= 1) {
        const float rating = player->mFielding;
        const float bobbleMax = 10.0f;
        const float dropMax = 20.0f;
#line 712 "C:/mvp2004/source/common/animation/goals/userpickupballgoal.cpp"
        mWillBobble = scene->RandomFloat(bobbleMax, __FILE__, __LINE__) > rating + bobbleMax - 1.0f;
        mWillDrop = scene->RandomFloat(dropMax, __FILE__, __LINE__) > rating + dropMax - 1.0f;
    }
    if (player->mSlot == kSlotCatcher)
        player->mChooserValues.SetInUse(kValue48, 1);
    switch (mMode) {
    case PICKUP_STAND:
        mode = UpdateStand(player, speed);
        break;
    case PICKUP_TURN:
        mode = UpdateTurn(player, speed);
        break;
    case PICKUP_RUN:
        mode = UpdateRun(player, speed);
        break;
    case PICKUP_LEAP:
        mode = UpdateLeap(player, speed);
        break;
    case PICKUP_FACE_HOME:
    case PICKUP_FACE_SECOND:
    case PICKUP_FACE_RUNNER:
    case PICKUP_FACE_HOME_LOW:
        mode = UpdateFacing(player, speed);
        break;
    case PICKUP_COVER_BASE:
        mode = UpdateCoverBase(player, speed);
        break;
    case PICKUP_STRAFE:
        mode = UpdateStrafe(player, speed);
        break;
    case PICKUP_PLAYING:
        mode = UpdatePickup(player, speed);
        break;
    case PICKUP_TAG:
        mode = UpdateTag(player, speed);
        break;
    case PICKUP_CHASE:
        mode = UpdateChase(player, speed);
        break;
    case PICKUP_STOP_RUN:
    case PICKUP_STOP_STRAFE:
        mode = UpdateStop(player);
        break;
    }
    if (mode != mMode) {
        mMode = mode;
        switch (mode) {
        case PICKUP_STAND:
            mode = UpdateStand(player, speed);
            break;
        case PICKUP_RUN:
            mode = UpdateRun(player, speed);
            break;
        case PICKUP_FACE_HOME:
        case PICKUP_FACE_SECOND:
        case PICKUP_FACE_RUNNER:
        case PICKUP_FACE_HOME_LOW:
            mode = UpdateFacing(player, speed);
            break;
        case PICKUP_STRAFE:
            mode = UpdateStrafe(player, speed);
            break;
        case PICKUP_CHASE:
            mode = UpdateChase(player, speed);
            break;
        case PICKUP_STOP_RUN:
        case PICKUP_STOP_STRAFE:
            mode = UpdateStop(player);
            break;
        }
    }
    mMode = mode;
    return 1;
}

// Sorts the pickup animations into four groups; 0 is for one that is no pickup.
int cUserPickupBallGoal::GetPickupGroup(const cAnimationNode* node)
{
    switch ((int)node->mKindId) {
    case (int)0xEE1B6C46:
    case (int)0x8249F53C:
    case (int)0x9CEA8000:
    case (int)0xE433AA50:
    case (int)0xF4318E1D:
    case 0x1F8D6080:
    case 0x512ADB3C:
        return 2;
    case (int)0xDDC7F61B:
    case 0x6545C691:
        return 4;
    case (int)0x97DAA625:
    case (int)0x9FE2E6D1:
    case (int)0xB9FDE5E3:
    case (int)0xCA50EF74:
    case (int)0xFBBC2A99:
    case 0x1A9F719F:
    case 0x4901B7BC:
    case 0x5112B944:
    case 0x51A70327:
        return 3;
    case (int)0xA68012D3:
    case (int)0x8C1988B6:
    case (int)0x8CFB37B7:
    case (int)0x9D803AF7:
    case (int)0xDB7AB022:
    case (int)0xC0F46231:
    case (int)0xE14981C4:
    case (int)0xE9868307:
    case 0x34CFAED1:
    case 0x0C0032D1:
    case 0x07CBFA4B:
    case 0x0E246B08:
    case 0x36E74862:
    case 0x5C53C627:
    case 0x7BF65171:
        return 1;
    default:
        return 0;
    }
}

// Plays a leap or a dive to its end. The animation has an event at which the fielder can run on, or
// else one at which they stand again; the time of the other is put out of the way.
int cUserPickupBallGoal::UpdateLeap(cPlayer* player, float)
{
    if (!player)
        return PICKUP_LEAP;
    const float time = player->mScene->GetFrameTime();
    if (!mHasEventTimes) {
        mHasEventTimes = true;
        float pickupTime = 0.0f;
        cAnimationState state;
        state.mFlags = 0;
        player->mNodes618[0]->PlayAhead(&state, mAnimation, cCatchBall::TYPE_ID, &pickupTime, 0);
        mPickupTime = time + pickupTime;
        state.mFlags = 0;
        float standTime = 0.0f;
        if (player->mNodes618[0]->PlayAhead(&state, mAnimation, cLeaveToStand::TYPE_ID, &standTime,
                                            0) &
            cAnimationNode::kReached) {
            mStandTime = time + standTime;
            mRunOnTime = time + 9999.0f;
            if (mStandTime < mPickupTime)
                mStandTime = mPickupTime;
        }
        state.mFlags = 0;
        float runOnTime = 0.0f;
        if (player->mNodes618[0]->PlayAhead(&state, mAnimation, cLeaveToRun::TYPE_ID, &runOnTime,
                                            0) &
            cAnimationNode::kReached) {
            mRunOnTime = runOnTime + time;
            mStandTime = time + 9999.0f;
            if (mRunOnTime < mPickupTime)
                mRunOnTime = mPickupTime;
        }
    }
    if (time > mStandTime) {
        player->SetRunSpeed(0.0f);
        mHasEventTimes = false;
        return PICKUP_STAND;
    }
    if (mRunOnTime <= time) {
        mHasEventTimes = false;
        return PICKUP_RUN;
    }
    mIsStrafing = false;
    return PICKUP_LEAP;
}

// Stands, facing the ball or the way the user steers. One who faces more than 22.5 degrees off
// turns first.
int cUserPickupBallGoal::UpdateStand(cPlayer* player, float speed)
{
    if (!player)
        return PICKUP_STAND;
    cAnimationNode* node = player->mNodes618[0];
    unsigned int next = node->mUnk83C;
    cBallActor* ball = player->mScene->mBall;
    unsigned int kind = node->mKindId;
    unsigned int stand = 0xEA68D008;
    const float heading = node->GetHeading();
    if (!mHasRun && (kind == 0xBC3E4517 || kind == 0x71D2D816))
        stand = 0xBC3E4517;
    int mode = ChooseMode(player, speed, mMode);
    if (mHelp == HELP_GROUND_BALL &&
        (IsAnimationCode8(player, 0) || IsAnimationCode3_4_7Or16(player, 0)))
        stand = 0xBC3E4517;
    int pickup = ChoosePickup(player, speed);
    if (pickup != PICKUP_NO_CHANGE)
        return pickup;
    if (mode != PICKUP_STAND)
        return mode;
    if (IsAnimationCode12(player, 0))
        return PICKUP_STAND;
    const float way = GetWayHeading(player);
    const float turn = AngleBetween(heading, way);
    bool mustTurn = Abs(turn) > 3.141593f / 8.0f;
    if (HasFlyBallHelp()) {
        if (!mustTurn || kind == 0x27C57C8B || next == 0x27C57C8B)
            stand = 0x27C57C8B;
        if (WaitForFlyBall(player, way, stand)) {
            mTurnStarted = false;
            mIsStrafing = false;
            return mode;
        }
        player->mChooserValues.SetInUse(kValue36, IsTeammateNear(player, mFieldingPoint));
    }
    if (IsAnimationCode9Or11(player, 0) || IsAnimationCode24(player, 0)) {
        bool hasBall = mUnk38 != kPaceWalk && mUnk38 != kPaceJog && ball->mAttachedPlayer == player;
        player->mChooserValues.SetInUse(kValue15, hasBall);
        const float turn = AngleBetween(heading, way);
        player->mChooserValues.SetValue(kValue19, turn);
        player->mChooserValues.SetValue(kValue23, 0.0f);
    }
    node->SetState(stand, false, 0);
    player->SetPlayRate(-1.0f);
    kind = node->mKindId;
    if (kind == stand) {
        mTurnStarted = false;
        mIsStrafing = false;
        if (mode == PICKUP_STAND && mustTurn)
            mode = PICKUP_TURN;
    }
    return mode;
}

// Takes the ball to the corner of the base that the runner has to pass, and tags the runner when
// the way there leads to it.
int cUserPickupBallGoal::UpdateCoverBase(cPlayer* player, float speed)
{
    if (!player)
        return PICKUP_STAND;
    cBallActor* ball = player->mScene->mBall;
    int mode = ChooseMode(player, speed, mMode);
    if (ball->mAttachedPlayer == player && mRunner) {
        LookAtRunner(player, mRunner);
        if (!mMovement->mHasDestination) {
            mMovement->Reset();
            mMovement->mRunnerToTag = mRunner;
            COORD3 base = kBasePositions[mBase];
            COORD3 direction = Subtract(mRunner->mPosition, base);
            mMovement->SetDestination(mBaseCorner);
            mMovement->SetDirection(direction);
            mMovement->SetUnk38(3);
            mMovement->SetUnk40(5);
        }
        int result = mMovement->Update(player);
        if (result == 0 || result == 2) {
            mMovement->ClearResult();
            player->mNodes618[0]->SetState(0xEA68D008, false, 0);
            return PICKUP_STAND;
        }
        if (result == 3) {
            mAnimation = player->mNodes618[0]->mUnk83C;
            mHasEventTimes = false;
            return PICKUP_TAG;
        }
        if (mode != PICKUP_COVER_BASE) {
            mMovement->ClearResult();
            player->mNodes618[0]->SetState(0xEA68D008, false, 0);
        }
        return mode;
    }
    return PICKUP_STAND;
}

// Turns on the spot until the fielder faces the right way to within 5 degrees. The turn does not
// start from an animation that it cannot follow, or under a ball that comes straight down.
int cUserPickupBallGoal::UpdateTurn(cPlayer* player, float speed)
{
    if (!player)
        return PICKUP_TURN;
    cAnimationNode* node = player->mNodes618[0];
    unsigned int kind = node->mKindId;
    const float heading = node->GetHeading();
    int mode = ChooseMode(player, speed, mMode);
    int pickup = ChoosePickup(player, speed);
    if (pickup != PICKUP_NO_CHANGE)
        return pickup;
    const float way = GetWayHeading(player);
    const float turn = AngleBetween(heading, way);
    if (!mTurnStarted) {
        if (Abs(turn) < 3.141593f / 8.0f)
            return PICKUP_STAND;
    } else {
        if (Abs(turn) < 5.0f * 3.141593f / 180.0f)
            return PICKUP_STAND;
        if (node->GetAnimationTime(0) > 0.95f)
            return PICKUP_STAND;
    }
    if (HasFlyBallHelp()) {
        COORD3 velocity = player->mScene->mBall->GetVelocityAfter(0.0f);
        if (velocity.y * velocity.y > GroundLengthSquared(velocity) * 30.0f)
            return PICKUP_STAND;
    }
    switch (kind) {
    case 0x7A3DB77D:
    case 0x27C57C8B:
    case 0x0E42832C:
    case 0x7942CA79:
    case 0xEA68D008:
    case 0xB4F5C907:
    case 0xEFF17291:
    case 0xFFE46816:
        break;
    default:
        return PICKUP_STAND;
    }
    if (!mTurnStarted && kind != 0xB4F5C907) {
        player->SetPlayRate(-1.0f);
        player->mChooserValues.SetValue(kValue16, turn);
        player->mChooserValues.SetValue(kValue17, 0.0f);
        player->mChooserValues.SetInUse(kValue15,
                                    player->mScene->mBall->mAttachedPlayer == player);
        player->mChooserValues.SetValue(kValueDiveDirection, way);
    }
    player->mPos948.y = -1000.0f;
    node->SetState(0xB4F5C907, false, 0);
    if (mode == PICKUP_TURN && kind != 0xB4F5C907)
        return PICKUP_TURN;
    mTurnStarted = true;
    mIsStrafing = false;
    return mode;
}

// The way to face: where the user steers, else at the ball or the runner, else at the mound.
float cUserPickupBallGoal::GetWayHeading(cPlayer* player)
{
    float heading = player->mNodes618[0]->GetHeading();     // replaced in every case below
    if (mHasHeading) {
        heading = mHeading;
    } else if (mHasFacingHeading) {
        heading = mFacingHeading;
    } else {
        COORD3 position = player->GetGroundPosition();
        heading = HeadingTo(position, kMoundPosition);
    }
    return heading;
}

// Has the fielder face one point from another; returns whether they are more than a yard apart. For
// closer ones it leaves the facing as it was.
int cUserPickupBallGoal::FaceFrom(COORD3 from, COORD3 to)
{
    if (FlatLengthSquared(Subtract(from, to)) > 36.0f * 36.0f) {
        mFacingHeading = HeadingTo(from, to);
        mHasFacingHeading = true;
        return 1;
    }
    return 0;
}

// Notes where and when the fielding AI expects the ball to be fielded, the first time it knows.
void cUserPickupBallGoal::FindFieldingPoint(cTPScene* scene, cBallActor*)
{
    if (mHasFieldingPoint)
        return;
    cFielderAI* fielderAI = scene->mUnk700->mFielderAI;
    COORD3 point = gZeroCoord3;
    float left = 0.0f;
    if (fielderAI->GetTimedFieldingPoint(&point, &left)) {
        const float time = scene->GetFrameTime();
        mFieldingPoint = point;
        mFieldingTime = time + left;
        mHasFieldingPoint = true;
    }
}

// Whether a wall as high as this is within ten feet ahead of the fielder.
int cUserPickupBallGoal::IsWallAhead(cPlayer* player, float height)
{
    const float reach = 120.0f;
    COORD3 way = Scale(player->GetHeadingVector(), reach);
    way.y = height;
    COORD3 from = player->mPosition;
    from.y += height;
    COORD3 to = Add(from, way);
    to.y = from.y;
    COORD3 end = gZeroCoord3;
    // Neither the scene nor the matrix is used.
    cTPScene* scene = GetMovementRequestScene(this);
    MATRIX3 rotation;
    return player->SlideAlongWalls(from, to, &end, 0, 0);
}

// Picks a climb or a leap at a wall. Without a wall ahead the fielder turns the way the stick
// points on the screen and looks for one there; the camera decides which way up is. Returns 0, with
// the fielder turned back, when there is none.
unsigned int cUserPickupBallGoal::GetWallClimb(cPlayer* player, int octant, bool running)
{
    COORD3 point;
    int hasWall = 0;
    const float heading = player->mNodes618[0]->GetHeading();
    if (IsWallAhead(player, 6.0f) == 1) {
        hasWall = 1;
    } else {
        const float far = 18000.0f;
        if (octant == 5 || octant == 6 || octant == 7) {
            point = GetBasePosition(BASE_THIRD);
            point.z -= far;
            hasWall = TurnToWall(player, point);
        }
        if (!hasWall && (octant == 1 || octant == 2 || octant == 3)) {
            point = GetBasePosition(BASE_FIRST);
            point.x -= far;
            hasWall = TurnToWall(player, point);
        }
        if (!hasWall && (octant == 0 || octant == 7 || octant == 1)) {
            if (strcmp(GetMovementRequestScene(this)->GetLayerCamera(1)->GetFieldingCamera(),
                       "BehindHomeFirst ") == 0 ||
                strcmp(GetMovementRequestScene(this)->GetLayerCamera(1)->GetFieldingCamera(),
                       "BehindHomeThird ") == 0) {
                point = GetBasePosition(BASE_HOME);
                point.x -= far;
                point.z -= far;
            } else {
                point = GetBasePosition(BASE_HOME);
                COORD3 diagonal = { 90.0f, 1.0f, 90.0f };
                COORD3 position = player->mPosition;
                if (Side(diagonal, position) < 0.0f) {
                    point.x += far;
                    point.z += 9000.0f;
                } else {
                    point.x += 9000.0f;
                    point.z += far;
                }
            }
            hasWall = TurnToWall(player, point);
        }
    }
    if (hasWall) {
        bool isLow = !IsWallAhead(player, 54.0f);
        int kind;
        unsigned int animation;
        if (running) {
            kind = isLow ? 2 : 0;
            animation = 0x61469778;
        } else {
            kind = isLow ? 3 : 1;
            animation = 0x0B0B3C8F;
        }
        player->mChooserValues.SetInUse(kValue35, kind);
        return animation;
    }
    player->SetWrappedHeading(heading);
    return 0;
}

// Turns the fielder to a point beyond the walls; returns whether a wall is ahead then.
int cUserPickupBallGoal::TurnToWall(cPlayer* player, COORD3 point)
{
    const float way = HeadingTo(player->mPosition, point);
    const float heading = player->mNodes618[0]->GetHeading() +
                          AngleBetween(way, player->mNodes618[0]->GetHeading());
    player->SetWrappedHeading(heading);
    return IsWallAhead(player, 6.0f);
}

// Whether the game keeps the fielder under a fly ball.
bool cUserPickupBallGoal::HasFlyBallHelp()
{
    return mHelp == HELP_FLY_BALL;
}

// Starts a pickup of this ball when one fits. Returns 0 for none, 1 for a pickup and 2 for a leap
// or a dive that the user asked for.
int cUserPickupBallGoal::GetRunupSelection(cPlayer* player, cBallActor* ball, bool running,
                                           bool standing, bool fast)
{
    return SelectRunup(player, ball, running, standing, fast);
}

// The work of GetRunupSelection. No pickup starts while the fielder catches or before the animation
// they are in can end.
int cUserPickupBallGoal::SelectRunup(cPlayer* player, cBallActor* ball, bool running, bool standing,
                                     bool fast)
{
    if (!player)
        return 0;
    if (!ball)
        return 0;
    if (IsAnimationCode20To27(player, 0))
        return 0;
    // Only the time is asked for, so the state goes without the place it claims to have.
    cAnimationState state;
    state.mFlags = cAnimationState::kHasTransform;
    float time;
    player->mNodes618[0]->PlayAhead(&state, 0xB10CE722, lbl_806242B0, &time, 0);
    if (time > 0.0f)
        return 0;
    cAnimationNode* node = player->mNodes618[0];
    UpdateTimers();
    RumbleForPlay(player, node);
    cPickupOptions options = GetOptions(player, ball, running, standing);
    if (fast)
        options.mStandFast = true;
    int selection = 0;
    if (mStickStarted) {
        int octant = GetRightStickOctant(player->mScene->GetControllerSlot(4), 0);
        cPickupOptions asked = GetStickOptions(player, octant, running, standing, options);
        selection = PlayStickPickup(player, node, octant, running, standing, asked);
    } else if (!player->GetAction6Data() && !mHasEventTimes &&
               PlayPickup(player, node, running, standing, options)) {
        selection = 1;
    }
    return selection;
}

// Works out which ways of taking the ball fit, a third of a second from now, for a fielder on the
// run and for one who stands.
cPickupOptions cUserPickupBallGoal::GetOptions(cPlayer* player, cBallActor* ball, bool running,
                                               bool standing)
{
    cPickupOptions options;
    memset(&options, 0, sizeof(options));
    unsigned int kind = player->mNodes618[0]->mKindId;
    const float part = player->mNodes618[0]->GetAnimationTime(0);
    COORD3 velocity = ball->GetVelocityAfter(0.35f);
    COORD3 ballPosition = ball->mPosition;
    const float speed = Length(velocity);
    const float ballHeading = atan2f(velocity.x, velocity.z);
    const float slope = velocity.y / speed;
    bool inAir = ball->GetPoseStateAtOffset(0.1f) == BALL_IN_AIR;
    COORD3 position = player->GetGroundPosition();
    const float heading = player->mNodes618[0]->GetHeading();
    bool isFar = GroundLengthSquared(position) > 1800.0f * 1800.0f;
    const float turn = Abs(AngleBetween(ballHeading, heading));
    options.mRun = true;
    options.mStand = true;

    // The ball is always there by now, so asking for it here does nothing.
    bool bobble = false;
    bool drop = false;
    if (ball && ball->mAction == BALL_HIT) {
        if (gBobbleHitBallActive)
            bobble = true;
        if (gDropHitBallActive)
            drop = true;
    }
    if (gAlwaysBobblePickup || gAlwaysDropPickup || bobble || drop) {
        options.mRun = false;
        options.mStand = false;
    }

    // From here on the options are cleared once more, one group at a time.
    options.mFlyWaiting = false;
    options.mFly = false;
    const float time = player->mScene->GetFrameTime();
    if (time < mFallTime && ballPosition.y > 72.0f) {
        if (kind == 0x27C57C8B || kind == 0xEF34393E || (kind == 0xFD9C5036 && part > 0.7f))
            options.mFlyWaiting = true;
        options.mFly = !options.mFlyWaiting;
    }

    options.mBobble = mWillBobble && speed > gBobbleSpeed * 17.6f;
    options.mDrop = mWillDrop && speed > gBobbleSpeed * 17.6f;
    if (gAlwaysBobblePickup || bobble)
        options.mBobble = true;
    if (gAlwaysDropPickup || drop)
        options.mDrop = true;
    if (gNeverBobblePickup)
        options.mBobble = false;
    if (gNeverDropPickup)
        options.mDrop = false;

    int rolling = GetRollingSpeedKind(player, ball, 0.35f);
    options.mMedium = false;
    options.mMediumBobble = false;
    if (rolling == 3) {
        options.mMedium = true;
        options.mMediumBobble = mWillBobble;
    }
    options.mSlow = false;
    if (rolling == 2) {
        options.mRun = false;
        options.mSlow = true;
    }
    options.mStillAhead = false;
    options.mStillLeft = false;
    options.mStillRight = false;
    options.mStillBehind = false;
    if (rolling == 1) {
        options.mRun = false;
        if (!mHasFacingHeading) {
            options.mStillAhead = true;
        } else {
            const float moundHeading = HeadingTo(position, kMoundPosition);
            float moundTurn = AngleBetween(heading, moundHeading);
            if (player->IsLeftHanded())
                moundTurn = -moundTurn;
            if (Abs(AngleBetween(moundTurn, 0.0f)) <= 3.1415927f / 4.0f)
                options.mStillAhead = true;
            if (Abs(AngleBetween(moundTurn, -3.1415927f / 2.0f)) <= 3.1415927f / 4.0f)
                options.mStillLeft = true;
            if (Abs(AngleBetween(moundTurn, 3.1415927f / 2.0f)) <= 3.1415927f / 4.0f)
                options.mStillRight = true;
            if (Abs(AngleBetween(moundTurn, 3.1415927f)) <= 3.1415927f / 4.0f)
                options.mStillBehind = true;
        }
    }

    if (running) {
        options.mRunAway = speed > 24.0f && turn < 3.141593f / 4.0f && ballPosition.y > 72.0f;
        if (player->IsSecondaryFielder()) {
            options.mRunAwayInAir = inAir && options.mRunAway;
            options.mRunSlide = inAir;
            options.mRunLeap = !options.mFly && ballPosition.y > 84.0f &&
                               turn > 3.141593f / 2.0f && fabsf(slope) < 0.2f;
            if (isFar)
                options.mRunDive = inAir && speed > 45.0f * 17.6f;
            else
                options.mRunDive = inAir && speed > 90.0f * 17.6f;
        }
    }
    if (standing && player->IsSecondaryFielder()) {
        options.mStandFast = false;
        options.mStandDive = false;
        if (!isFar) {
            float fastSpeed = 90.0f * 17.6f;
            float diveSpeed = 100.0f * 17.6f;
            if (speed > fastSpeed)
                options.mStandFast = true;
            if (speed > diveSpeed && RollFastDive(player))
                options.mStandDive = true;
        }
        options.mStandLeap = !options.mFly && ballPosition.y > 84.0f && ballPosition.y < 102.0f &&
                             turn > 3.141593f / 2.0f && fabsf(slope) < 0.1f;
    }
    options.mRunFar = isFar && options.mRun;
    return options;
}

// Turns the way the right stick points into the leap or the dive that it asks for: up for a leap,
// down for a slide and any other way for a dive. By a wall a dive becomes a leap. The stick's
// eighths count from 0 for up, clockwise.
cPickupOptions cUserPickupBallGoal::GetStickOptions(cPlayer* player, int octant, bool running,
                                                    bool standing, cPickupOptions options)
{
    cPickupOptions asked;
    memset(&asked, 0, sizeof(asked));
    if (running) {
        switch (octant) {
        case 0:
            asked.mRunLeap = true;
            asked.mRunAway = false;     // as it was already
            break;
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
            asked.mRunDive = true;
            asked.mRunAwayInAir = options.mRunAway;
            break;
        case 4:
            asked.mRunSlide = true;
            break;
        }
        if (options.mRunDive && (octant == 3 || octant == 4 || octant == 5)) {
            int left = GetLeftStickOctant(player->mScene->GetControllerSlot(4), 0);
            if (left == 7 || left <= 1 || (left >= 3 && left <= 5)) {
                asked.mRunDive = false;
                asked.mRunSlide = true;
            }
        }
        if ((asked.mRunAwayInAir || asked.mRunDive) && IsWallAhead(player, 6.0f)) {
            asked.mRunAwayInAir = false;
            asked.mRunDive = false;
            asked.mRunLeap = true;
        }
    }
    if (standing) {
        switch (octant) {
        case 0:
            asked.mStandLeap = true;
            break;
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
            asked.mStandDive = true;
            break;
        }
    }
    return asked;
}

// Starts the first pickup that fits and that the animation playing can go on to. There is none for
// a ball that is about to go over the wall. Returns whether one starts. The kind it notes is 1 on the
// run and 2 standing, though two of the running ones get 2.
bool cUserPickupBallGoal::PlayPickup(cPlayer* player, cAnimationNode* node, bool running,
                                     bool standing, cPickupOptions options)
{
    cBallActor* ball = GetMovementRequestScene(this)->mBall;
    const float overWallTime = ball->GetOverWallTime();
    if (overWallTime < 0.0f || ball->mFlightTime + 0.3f <= overWallTime) {
        if (running) {
            if ((options.mRunAwayInAir && node->SetState(0xDB7AB022, false, 0)) ||
                (options.mRunDive && node->SetState(0x0E246B08, false, 0)) ||
                (options.mRunDive && node->SetState(0xF4318E1D, false, 0)) ||
                (options.mRunDive && node->SetState(0x4C226115, false, 0)) ||
                (options.mRunLeap && node->SetState(0x512ADB3C, false, 0)) ||
                (options.mBobble && node->SetState(0xEE1B6C46, false, 0)) ||
                (options.mDrop && node->SetState(0x8CFB37B7, false, 0)) ||
                (options.mMedium && node->SetState(0x1F8D6080, false, 0)) ||
                (options.mSlow && node->SetState(0x9D44D7EE, false, 0)) ||
                (options.mStillAhead && node->SetState(0x5C53C627, false, 0)) ||
                (options.mStillLeft && node->SetState(0xC0F46231, false, 0)) ||
                (options.mStillRight && node->SetState(0xE14981C4, false, 0)) ||
                (options.mStillBehind && node->SetState(0x9D803AF7, false, 0)) ||
                (options.mMediumBobble && node->SetState(0xD484ACC6, false, 0)) ||
                (options.mRunFar && node->SetState(0x8249F53C, false, 0)) ||
                (options.mRun && node->SetState(0xE433AA50, false, 0)) ||
                (options.mRun && node->SetState(0x9CEA8000, false, 0)) ||
                (options.mRun && node->SetState(0x8C1988B6, false, 0))) {
                mAnimation = node->mUnk83C;
                mHasEventTimes = false;
                if (mAnimation == 0x7BF65171 || mAnimation == 0x0E246B08)
                    mPickupKind = 2;
                else
                    mPickupKind = 1;
                return true;
            }
        }
        if (standing) {
            if ((options.mFlyWaiting && node->SetState(0xFA01EA4A, false, 0)) ||
                (options.mFly && node->SetState(0x34CFAED1, false, 0)) ||
                (options.mStandDive && node->SetState(0xA68012D3, false, 0)) ||
                (options.mBobble && node->SetState(0x0C0032D1, false, 0)) ||
                (options.mDrop && node->SetState(0x1407B459, false, 0)) ||
                (options.mStand && node->SetState(0x07CBFA4B, false, 0)) ||
                (options.mStandFast && node->SetState(0x36E74862, false, 0)) ||
                (options.mStandLeap && node->SetState(0xE9868307, false, 0))) {
                mAnimation = node->mUnk83C;
                mPickupKind = 2;
                mHasEventTimes = false;
                return true;
            }
        }
    }
    return false;
}

// Starts what the right stick asks for. The wait that comes first is always over, as UpdateTimers
// begins it below 0. A pickup that is as good as certain is tried first and returns 1; then a climb
// at a wall, a leap or a dive, for 2. Returns 0 for none.
int cUserPickupBallGoal::PlayStickPickup(cPlayer* player, cAnimationNode* node, int octant,
                                         bool running, bool standing, cPickupOptions options)
{
    if (mStickTime > 0.0f)
        return 0;
    unsigned int animation = 0;
    mStickStarted = false;
    if (!player->GetAction6Data()) {
        if (IsStandingAnimation(player, 0)) {
            if (node->SetState(0x36E74862, false, 0))
                animation = 0x36E74862;
        } else if (node->SetState(0xF4318E1D, false, 0)) {
            animation = 0xF4318E1D;
        } else if (node->SetState(0x4C226115, false, 0)) {
            animation = 0x4C226115;
        }
    }
    if (animation) {
        mHasEventTimes = false;
        mAnimation = animation;
        return 1;
    }
    animation = GetWallClimb(player, octant, running);
    if (!animation) {
        if (running) {
            if (options.mRunSlide &&
                !IsControllerControlActive(player->mScene->GetControllerSlot(4), 0xBE))
                animation = 0xC3879806;
            // A leap that was asked for and every other case get the same animation.
            else if (options.mRunLeap &&
                     !IsControllerControlActive(player->mScene->GetControllerSlot(4), 0xBE))
                animation = 0x1D2A62BD;
            else
                animation = 0x1D2A62BD;
        } else if (standing) {
            if (options.mStandDive)
                animation = 0x125671E2;
            else if (octant != 4)
                animation = 0x1259EE16;
        }
    }
    if (animation) {
        node->SetState(animation, false, 0);
        mHasEventTimes = false;
        mAnimation = animation;
        return 2;
    }
    return 0;
}

// Runs down the stick's times once a frame: the wait before the leap or the dive that it asks for,
// which begins a frame below 0 and so never holds anything up, and the third of a second in which
// the stick is not looked at again.
void cUserPickupBallGoal::UpdateTimers()
{
    mStickWait -= gFrameStep * (1.0f / 60.0f);
    if (mStickWait > 0.0f)
        mStickPickup = false;

    if (mStickStarted) {
        mStickTime -= gFrameStep * (1.0f / 60.0f);
    } else if (mStickPickup) {
        mStickTime = -1.0f / 60.0f;
        mStickStarted = true;
        mStickWait = 1.0f / 3.0f;
    }
}

// Is to shake the controller once when a chooser would answer a play at the wall with an animation.
// It never does: it asks no chooser between clearing the answer and testing it (EA's mistake).
void cUserPickupBallGoal::RumbleForPlay(cPlayer*, cAnimationNode*)
{
    if (gWallPlay == 0) {
        SetAnimationQuery(1);
        if (lbl_806EF9D4) {
            gWallPlay = 2;
            StartControllerRumble(GetMovementRequestScene(this)->GetControllerSlot(4), RUMBLE_GAME, 8,
                        gWallPlayRumble);
        }
        SetAnimationQuery(0);
    }
}

// Runs one way and faces another: the ball that comes. The strafe goes by the angle between the
// two, and its animation plays as fast as the fielder moves. A fielder who breaks off a pickup, as
// someone else has the ball, runs first.
int cUserPickupBallGoal::UpdateStrafe(cPlayer* player, float speed)
{
    COORD3 position = player->GetGroundPosition();
    cAnimationNode* node = player->mNodes618[0];
    const float heading = node->GetHeading();
    cTPScene* scene = player->mScene;
    unsigned int kind = node->mKindId;
    cBallActor* ball = scene->mBall;
    int group = GetPickupGroup(node);
    cPlayer* holder = ball->mAttachedPlayer;
    if (group && holder != player) {
        switch (kind) {
        case 0x7BF65171:
        case 0x125671E2:
        case 0x0E246B08:
        case 0x1D2A62BD:
        case 0x5112B944:
        case 0xA68012D3:
        case 0x97DAA625:
        case 0xC3879806:
        case 0xFBBC2A99:
            break;
        default: {
            const float runSpeed = player->mFloat724;
            player->SetRunSpeed(runSpeed);
            node->StartState(0x2D9F492A, 10.0f, 0);
            return PICKUP_STRAFE;
        }
        }
    }
    int mode = ChooseMode(player, speed, mMode);
    int pickup = ChoosePickup(player, speed);
    if (pickup != PICKUP_NO_CHANGE)
        return pickup;
    if (mode != PICKUP_STRAFE)
        return mode;
    if (mStopFrames >= 0)
        return PICKUP_STRAFE;

    const float walkSpeed = player->GetWalkSpeed();
    const float runSpeed = player->mFloat724;
    const float middleSpeed = (walkSpeed + runSpeed) * 0.5f;
    int pace = 3;
    if (speed < middleSpeed)
        pace = 0;
    player->SetValue03(pace);
    const float way = mHasHeading ? mHeading : mFacingHeading;
    player->SetValue02(way);
    player->mChooserValues.SetValue(kValueDiveDirection, way);
    if (!IsAnimationCode12(player, 0))
        mLastRunHeading = way;
    if (mHasHeading && IsAnimationCode9Or11(player, 0) && mMayFinishTurn) {
        COORD3 ahead = Add(position, Scale(Scale(HeadingDirection(way), 20.0f), 12.0f));
        float direction = 0.0f;
        float limit = 80.0f * 3.141593f / 180.0f;
        if (!mHasRun)
            limit = 3.0f * 3.141593f / 4.0f;
        const float time = scene->GetFrameTime();
        if (time - mStillTime < 0.5f)
            limit = 2.0f * 3.141593f / 3.0f;
        if (ShouldFinishTurn(player, 0, ahead, ahead, &direction, 0, 0, limit, 0)) {
            player->mChooserValues.SetValue(kValue22, direction);
            node->SetState(0x88FFB3F9, false, 0);
            return PICKUP_STRAFE;
        }
    }
    if (!player->IsSecondaryFielder())
        mHasRun = true;

    if (IsAnimationCode13(player, 0)) {
        node->StartState(0xEA68D008, 5.0f, 0);
        return PICKUP_STOP_STRAFE;
    }
    if (IsAnimationCode12(player, 0)) {
        const float turn = AngleBetween(way, mLastRunHeading);
        if (Abs(turn) > 2.0f * 3.141593f / 3.0f) {
            cAnimationState state;
            state.mFlags = 0;
            float time = 0.0f;
            node->PlayAhead(&state, node->mUnk83C, lbl_806242B8, &time, 0);
            if (time > 5.0f / 60.0f) {
                node->StartState(0xEA68D008, 5.0f, 0);
                return PICKUP_STOP_STRAFE;
            }
        }
    }
    if (IsAnimationCode12(player, 0)) {
        if (kind == 0xCA0C5FC1 || kind == 0x44D39191)
            player->SetPlayRate(GetTurnPlayRate(player));
        else
            player->SetPlayRate(-1.0f);
    }

    bool isBehind = false;
    float turn = 0.0f;
    COORD3 velocity = ball->GetVelocityAfter(0.0f);
    if (GroundLengthSquared(velocity) > 176.0f * 176.0f) {
        const float ballHeading = GetHeading(Negate(velocity));
        isBehind = IsBehind(heading, way, ballHeading);
        turn = AngleBetween(ballHeading, way);
    }
    if (gGoalDebugOptionOne) {
        isBehind = Abs(AngleBetween(mFacingHeading, heading)) < 3.1415927f / 8.0f;
        turn = AngleBetween(mFacingHeading, way);
    }
    if (player->IsLeftHanded())
        turn = -turn;
    player->SetValue43(isBehind);
    // The cast drops the fraction, so a turn to the left is rounded towards the front, not to the
    // nearest strafe (EA's bug): the first entry of the table is never used.
    unsigned int strafe = kStrafes[(int)(turn * (4.0f / 3.1415927f) + 0.5f) + 4];
    if (kind == 0x3453C76B || kind == 0x44D39191)
        strafe = node->mUnk83C;
    node->SetState(strafe, false, 0);
    if (node->mKindId != strafe)
        return PICKUP_STRAFE;
    const float part = player->BlendTuningValues(0x48, 0.0f, 1.0f);
    const float fullSpeed = player->mFloat72C;
    const float strafeSpeed = fullSpeed * part;
    const float effort = RangePosition(walkSpeed, speed, fullSpeed);
    const float wantedSpeed = strafeSpeed * effort;
    float time = 0.0f;
    COORD3 end;
    MeasureFromStart(player, strafe, lbl_806242B4, &time, &end, 0, 0);
    const float animationSpeed = FlatLength(end) / time;
    float rate = wantedSpeed / animationSpeed;
    rate = CLAMP(rate, gMinStrafeRate, gMaxStrafeRate);
    player->SetPlayRate(rate);
    player->SetWrappedHeading(way);
    if (gGoalDebugOptionOne)
        player->LookAt(kMoundPosition, 0.2f, 0);
    mIsStrafing = true;
    return PICKUP_STRAFE;
}

// Runs the way the user steers, or to the ball. The fielder leans into a turn, and slows down for
// it and for running away from a ball in the air. A turn too sharp to run on from is played as
// such, or the fielder stops first.
int cUserPickupBallGoal::UpdateRun(cPlayer* player, float speed)
{
    COORD3 position = player->GetGroundPosition();
    cAnimationNode* node = player->mNodes618[0];
    const float heading = node->GetHeading();
    cTPScene* scene = player->mScene;
    const float now = scene->GetFrameTime();
    unsigned int kind = node->mKindId;
    cBallActor* ball = scene->mBall;
    int group = GetPickupGroup(node);
    cPlayer* holder = ball->mAttachedPlayer;
    if (group && holder != player) {
        switch (kind) {
        case 0x7BF65171:
        case 0x125671E2:
        case 0x0E246B08:
        case 0x1D2A62BD:
        case 0x4EEBDCEC:
        case 0x5112B944:
        case 0x9FE2E6D1:
        case 0xA68012D3:
        case 0x97DAA625:
        case 0xC3879806:
        case 0xCA50EF74:
        case 0xFBBC2A99:
            break;
        default: {
            const float runSpeed = player->mFloat724;
            player->SetRunSpeed(runSpeed);
            node->StartState(0x2D9F492A, 10.0f, 0);
            return PICKUP_RUN;
        }
        }
    }
    int mode = ChooseMode(player, speed, mMode);
    int pickup = ChoosePickup(player, speed);
    if (pickup != PICKUP_NO_CHANGE)
        return pickup;
    if (mode != PICKUP_RUN)
        return mode;
    if (mStopFrames >= 0)
        return PICKUP_RUN;

    player->SetValue03(mHasRun ? 3 : 2);
    player->SetRunSpeed(speed);
    float way;
    if (mHasHeading)
        way = mHeading;
    else
        way = mFacingHeading;
    player->mChooserValues.SetInUse(kValue43, 0);
    player->SetValue02(way);
    player->mChooserValues.SetValue(kValueDiveDirection, way);
    player->mChooserValues.SetValue(kValue00, 0.0f);
    if (!IsAnimationCode12(player, 0))
        mLastRunHeading = way;
    if (mHasHeading && IsAnimationCode9Or11(player, 0) && !gDisableNewUserControlLocomotion &&
        mMayFinishTurn) {
        COORD3 ahead = Add(position, Scale(Scale(HeadingDirection(way), 20.0f), 12.0f));
        float direction = 0.0f;
        float limit = 80.0f * 3.141593f / 180.0f;
        if (!mHasRun)
            limit = 3.0f * 3.141593f / 4.0f;
        const float time = scene->GetFrameTime();
        if (time - mStillTime < 0.5f)
            limit = 2.0f * 3.141593f / 3.0f;
        if (ShouldFinishTurn(player, 0, ahead, ahead, &direction, 0, 0, limit, 0)) {
            player->mChooserValues.SetValue(kValue22, direction);
            node->SetState(0x88FFB3F9, false, 0);
            return PICKUP_RUN;
        }
    }
    if (!player->IsSecondaryFielder())
        mHasRun = true;

    if (IsAnimationCode13(player, 0)) {
        node->StartState(0xEA68D008, 5.0f, 0);
        return PICKUP_STOP_RUN;
    }
    if (IsAnimationCode12(player, 0)) {
        const float turn = AngleBetween(way, mLastRunHeading);
        if (Abs(turn) > 2.0f * 3.141593f / 3.0f) {
            cAnimationState state;
            state.mFlags = 0;
            float time = 0.0f;
            node->PlayAhead(&state, node->mUnk83C, lbl_806242B8, &time, 0);
            if (time > 5.0f / 60.0f) {
                node->StartState(0xEA68D008, 5.0f, 0);
                return PICKUP_STOP_RUN;
            }
        }
    }
    if (IsAnimationCode12(player, 0)) {
        if (kind == 0xCA0C5FC1 || kind == 0x44D39191)
            player->SetPlayRate(GetTurnPlayRate(player));
        else
            player->SetPlayRate(-1.0f);
    }

    node->SetState(0x2D9F492A, false, 0);
    if (node->mKindId != 0x2D9F492A)
        return PICKUP_RUN;
    float turn = AngleBetween(way, player->mNodes618[0]->GetHeading());
    if (!GetPickupGroup(node) && (mHasHeading || mHasFacingHeading)) {
        // Nearly half a turn to the left goes round to the right.
        if (turn < -3.0f * 3.1415927f / 4.0f)
            turn += 2.0f * 3.1415927f;
        if (!ball->mAttachedPlayer)
            way = player->mNodes618[0]->GetHeading() + turn * 0.6f;
        else
            way = player->mNodes618[0]->GetHeading() + turn * 0.1f;
        player->SetWrappedHeading(way);
        float lean = turn * -1.0f / gFullLeanTurn;
        lean = CLAMP(lean, -1.0f, 1.0f);
        player->mChooserValues.SetValue(kValue00, lean);
    }
    float slowing = Abs(turn) / gFullSlowTurn;
    slowing = CLAMP(slowing, 0.0f, 1.0f);
    const float mostLost = speed * 0.2f;
    speed -= mostLost * slowing;
    if (mHasFacingHeading && now < mGroundTime) {
        const float away = Abs(AngleBetween(mFacingHeading, heading));
        float lost = (away - 3.1415927f / 2.0f) * 2.0f / 3.1415927f;
        lost *= 0.075f;
        lost = CLAMP(lost, 0.0f, 0.05f);
        speed *= 1.0f - lost;
    }
    player->SetRunSpeed(speed);
    mIsStrafing = false;
    return PICKUP_RUN;
}

// Moves the fielder where the user steers with their face to home plate, second base or the runner:
// under a fly ball, by the wall or into the way of a ground ball.
int cUserPickupBallGoal::UpdateFacing(cPlayer* player, float speed)
{
    cAnimationNode* node = player->mNodes618[0];
    COORD3 position = player->GetGroundPosition();
    const float heading = node->GetHeading();
    int mode = ChooseMode(player, speed, mMode);
    int pickup = ChoosePickup(player, speed);
    if (pickup != PICKUP_NO_CHANGE)
        return pickup;
    if (mode != PICKUP_FACE_RUNNER && mode != PICKUP_FACE_HOME && mode != PICKUP_FACE_SECOND &&
        mode != PICKUP_FACE_HOME_LOW)
        return mode;
    unsigned int move = mMode == PICKUP_FACE_HOME ? 0xEF34393E : 0x12A7B064;
    if (mMode == PICKUP_FACE_SECOND) {
        FaceFrom(position, kBasePositions[BASE_SECOND]);
    } else if (mMode == PICKUP_FACE_RUNNER) {
        if (mRunner)
            FaceFrom(position, mRunner->mPosition);
    } else {
        FaceFrom(position, kBasePositions[BASE_HOME]);
    }
    if (!HasFlyBallHelp() || !WaitForFlyBall(player, mFacingHeading, move)) {
        const float turn = AngleBetween(heading, mFacingHeading);
        player->mChooserValues.SetValue(kValue19, turn);
        const float direction = AngleBetween(mFacingHeading, mHeading);
        player->mChooserValues.SetValue(kValueStrafeDirection, direction);
        float time = 0.0f;
        COORD3 end = gZeroCoord3;
        MeasureFromPlayer(player, move, lbl_806242B4, &time, &end, 0, 0);
        COORD3 way = Subtract(end, position);
        way.y = 0.0f;
        float distance = Length(way);
        const float moveSpeed = distance / time;
        distance = CLAMP(distance, 12.0f, 120.0f);  // not used again
        player->SetRunSpeed(speed);
        player->SetPlayRate(-1.0f);
        float effort = speed / player->mFloat72C;
        effort = CLAMP(effort, 0.1f, 1.0f);
        const float wantedSpeed = mMode == PICKUP_FACE_HOME ? gFaceHomeSpeed : gFaceSpeed;
        const float rate = wantedSpeed / moveSpeed * effort;
        player->mChooserValues.SetValue(kValue10, rate);
        player->mChooserValues.SetValue(kValue34, mHeading);
        node->SetState(move, false, 0);
        if (node->mKindId != move)
            return mode;
        if (!player->IsSecondaryFielder())
            mHasRun = true;
        player->SetWrappedHeading(mFacingHeading);
    }
    mIsStrafing = true;
    return mode;
}

// Plays a pickup to the event that lets the fielder run on or stand. One who has not got the ball
// by the time of the pickup, as someone else has, stands.
int cUserPickupBallGoal::UpdatePickup(cPlayer* player, float)
{
    cTPScene* scene = player->mScene;
    const float time = scene->GetFrameTime();
    cAnimationNode* node = player->mNodes618[0];
    if (mHasEventTimes) {
        if (time > mStandTime) {
            player->SetRunSpeed(0.0f);
            mHasEventTimes = false;
            return PICKUP_STAND;
        }
        if (time > mRunOnTime) {
            player->SetRunSpeed(player->mFloat728);
            mHasEventTimes = false;
            return PICKUP_RUN;
        }
        if (time > mPickupTime && scene->mBall->mAttachedPlayer &&
            scene->mBall->mAttachedPlayer != player) {
            mHasEventTimes = false;
            return PICKUP_STAND;
        }
    }
    if (node->mKindId != mAnimation)
        return PICKUP_PLAYING;
    if (mHasEventTimes == false) {
        float pickupTime = 0.0f;
        cAnimationState state;
        state.mFlags = 0;
        player->mNodes618[0]->PlayAhead(&state, mAnimation, cCatchBall::TYPE_ID, &pickupTime, 0);
        mPickupTime = time + pickupTime;
        state.mFlags = 0;
        float standTime = 0.0f;
        if (player->mNodes618[0]->PlayAhead(&state, mAnimation, cLeaveToStand::TYPE_ID, &standTime,
                                            0) &
            cAnimationNode::kReached) {
            mStandTime = time + standTime;
            mRunOnTime = time + 9999.0f;
            if (mStandTime < mPickupTime)
                mStandTime = mPickupTime;
        }
        state.mFlags = 0;
        float runOnTime = 0.0f;
        if (player->mNodes618[0]->PlayAhead(&state, mAnimation, cLeaveToRun::TYPE_ID, &runOnTime,
                                            0) &
            cAnimationNode::kReached) {
            mRunOnTime = runOnTime + time;
            mStandTime = time + 9999.0f;
            if (mRunOnTime < mPickupTime)
                mRunOnTime = mPickupTime;
        }
        mHasEventTimes = true;
    }
    mIsStrafing = false;
    return PICKUP_PLAYING;
}

// Plays a tag until it is over, or until the fielder stands or throws.
int cUserPickupBallGoal::UpdateTag(cPlayer* player, float)
{
    const float time = player->mScene->GetFrameTime();
    cAnimationNode* node = player->mNodes618[0];
    if (mHasEventTimes && time > mPickupTime) {
        player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
        return PICKUP_STAND;
    }
    if (IsAnimationCode33(player, 0) || IsAnimationCode34(player, 0))
        return PICKUP_STAND;
    if (node->mKindId != mAnimation)
        return PICKUP_TAG;
    if (node->GetPreviousAnimationKind() != 0)
        return PICKUP_TAG;
    if (mHasEventTimes == false) {
        float tagTime = 0.0f;
        cAnimationState state;
        state.mFlags = 0;
        player->mNodes618[0]->PlayAhead(&state, mAnimation, cTagRunner::TYPE_ID, &tagTime,
                                        cAnimationNode::kEventEnd);
        mPickupTime = time + tagTime;
    }
    mHasEventTimes = true;
    mIsStrafing = false;
    return PICKUP_TAG;
}

// Runs after the runner with the ball and tags them when they are near enough.
int cUserPickupBallGoal::UpdateChase(cPlayer* player, float speed)
{
    cAnimationNode* node = player->mNodes618[0];
    unsigned int kind = node->mKindId;
    bool isRunning = IsRunningAnimation(player, 0);
    bool isStanding = IsStandingAnimation(player, 0);
    mAnimation = TryTag(player, mRunner, isRunning, isStanding, 1);
    if (mAnimation) {
        mHasEventTimes = false;
        return PICKUP_TAG;
    }
    if (!mRunner || !IsChasingRunner(player, mRunner))
        return PICKUP_RUN;
    float way;
    if (mHasHeading)
        way = mHeading;
    else
        way = mFacingHeading;
    player->SetPlayRate(-1.0f);
    player->mChooserValues.SetInUse(kValue43, 0);
    player->SetValue02(way);
    player->mChooserValues.SetValue(kValueDiveDirection, way);
    player->SetValue03(3);
    player->SetRunSpeed(speed);
    node->SetState(0x6A939117, false, 0);
    if (kind == 0x6A939117) {
        if (mUnk0C <= 3) {
            float time = 0.0f;
            COORD3 end;
            MeasureFromStart(player, 0x6A939117, lbl_806242B4, &time, &end, 0, 0);
            end.y = 0.0f;
            mChaseSpeed = Length(end) / time;
        }
        const float rate = speed / mChaseSpeed;
        player->SetPlayRate(rate);
        float turn = AngleBetween(way, player->mNodes618[0]->GetHeading());
        // Nearly half a turn to the left goes round to the right.
        if (turn < -3.0f * 3.1415927f / 4.0f)
            turn += 2.0f * 3.1415927f;
        way = player->mNodes618[0]->GetHeading() + turn * 0.1f;
        player->SetWrappedHeading(way);
        mIsStrafing = false;
        if (speed < player->GetWalkSpeed())
            return PICKUP_STAND;
    }
    return PICKUP_CHASE;
}

// Lets a stop play out before the fielder runs another way.
int cUserPickupBallGoal::UpdateStop(cPlayer* player)
{
    int pickup = ChoosePickup(player, player->GetSpeed());
    if (pickup != PICKUP_NO_CHANGE)
        return pickup;
    int mode = mMode;
    if (mode == PICKUP_STOP_RUN || mode == PICKUP_STOP_STRAFE) {
        if (player->mNodes618[0]->GetPreviousAnimationKind() == 0) {
            switch (mMode) {
            case PICKUP_STOP_RUN:
                return PICKUP_RUN;
            case PICKUP_STOP_STRAFE:
                return PICKUP_STRAFE;
            }
        }
        mode = mMode;
    }
    return mode;
}

// Sets a fielder who moves or stops under a fly ball for the last 0.8 seconds of its fall: starts
// the animation and turns them. Returns whether it did.
bool cUserPickupBallGoal::WaitForFlyBall(cPlayer* player, float heading, unsigned int animation)
{
    if (IsAnimationCode9Or11(player, 0) || IsAnimationCode8(player, 0) ||
        IsAnimationCode13To15(player, 0)) {
        const float time = player->mScene->GetFrameTime();
        if (mFallTime - time < 0.8f) {
            if (player->mNodes618[0]->mKindId != animation)
                player->mNodes618[0]->StartState(animation, 3.0f, 0);
            player->SetWrappedHeading(heading);
            return true;
        }
    }
    return false;
}

// Starts a pickup of a loose ball, or a tag by a fielder who has it, when it is time for one.
// Returns the mode to change to, or PICKUP_NO_CHANGE. It also turns the fielder's eyes, and works
// out where to face.
int cUserPickupBallGoal::ChoosePickup(cPlayer* player, float speed)
{
    COORD3 position = player->GetGroundPosition();
    cBallActor* ball = player->mScene->mBall;
    COORD3 ballPosition = ball->mPosition;
    if (!ball->mAttachedPlayer) {
        // A ball that comes down on the fielder says by its path where to face.
        if (!FaceFrom(position, ballPosition)) {
            if (ballPosition.y > 120.0f) {
                COORD3 velocity = ball->GetVelocityAfter(0.0f);
                const float ballHeading = GetHeading(Negate(velocity));
                mFacingHeading = ballHeading;
                mHasFacingHeading = true;
            }
        }
        LookAtBall(player, ball);

        bool standing = false;
        bool fast = false;
        bool running = mMode == PICKUP_RUN || mMode == PICKUP_STRAFE;
        if (running) {
            float runSpeed = player->mFloat724;
            if (mMode == PICKUP_STRAFE)
                runSpeed *= player->BlendTuningValues(0x48, 0.0f, 1.0f);
            if (speed < runSpeed)
                standing = true;
        } else {
            standing = true;
        }
        if (!standing || (IsAnimationCode8(player, 0) && speed > 0.0f)) {
            if (player->IsInfieldSlot()) {
                bool wasHit = ball->mAction == BALL_HIT || ball->mLastAction == BALL_HIT;
                if (wasHit) {
                    // An infielder waits for a ball that comes to them and that they would miss by
                    // running on.
                    COORD3 here = player->mPosition;
                    float distance = 0.0f;
                    ball->FindNearestTime(here, gWaitFrom, gWaitTo, 0, &distance);
                    if (distance < gWaitReach) {
                        if (IsAnimationCode10(player, 0)) {
                            standing = true;
                        } else {
                            const float heading = player->mNodes618[0]->GetHeading();
                            COORD3 further = Add(
                                here, Scale(Scale(HeadingDirection(heading), speed), 0.35f));
                            float furtherDistance = 0.0f;
                            ball->FindNearestTime(further, gWaitFrom, gWaitTo, 0,
                                                  &furtherDistance);
                            if (furtherDistance > gWaitMiss) {
                                standing = true;
                                float fastSpeed = 65.0f;
                                const float ballSpeed = LengthSquared(ball->GetVelocityAfter(0.3f));
                                if (ballSpeed > 17.6f * 17.6f * fastSpeed * fastSpeed &&
                                    !IsAnimationCode9Or11(player, 0))
                                    fast = true;
                            }
                        }
                    }
                }
            }
        }
        int selection = GetRunupSelection(player, ball, running, standing, fast);
        if (selection == 1)
            return PICKUP_PLAYING;
        if (selection == 2)
            return PICKUP_LEAP;
    } else {
        mHasFacingHeading = false;
        if (mRunner) {
            LookAtRunner(player, mRunner);
            mFacingHeading = HeadingTo(position, mRunner->mPosition);
            mHasFacingHeading = true;
            bool isRunning = IsRunningAnimation(player, 0);
            bool isStanding = !isRunning || IsStandingAnimation(player, 0);
            mAnimation = TryTag(player, mRunner, isRunning, isStanding, 1);
            if (mAnimation) {
                mHasEventTimes = false;
                return PICKUP_TAG;
            }
            if (speed > player->GetWalkSpeed() && IsChasingRunner(player, mRunner) == 1)
                return PICKUP_CHASE;
        }
    }
    return PICKUP_NO_CHANGE;
}

// Decides whether the game helps the user's fielder into the way of the ball, and how. The help
// needs a fielder who is close to the right place already, and is harder to lose than to get. For a
// ground ball only an infielder is helped, not one who runs in for the ball.
int cUserPickupBallGoal::GetHelp(cPlayer* player)
{
    int help = GetCoverHelp(player);
    if (help != HELP_NONE)
        return help;
    if (IsAnimationCode20To27(player, 0))
        return HELP_NONE;
    COORD3 position = player->GetGroundPosition();
    cTPScene* scene = player->mScene;
    cBallActor* ball = scene->mBall;
    const float time = scene->GetFrameTime();
    if (ball->mAction == BALL_HIT && !ball->mAttachedPlayer) {
        if (time < mWallTime) {
            FindFieldingPoint(scene, ball);
            if (gWallPlay == 1) {
                const float feet = mIsStrafing ? gWallHelpFeetOn : gWallHelpFeet;
                if (FlatLengthSquared(Subtract(position, mFieldingPoint)) <
                    144.0f * feet * feet)
                    return HELP_WALL;
            }
        }
        if (time < mFallTime) {
            FindFieldingPoint(scene, ball);
            const float feet = mIsStrafing ? gFlyBallHelpFeetOn : gFlyBallHelpFeet;
            if (FlatLengthSquared(Subtract(position, mFieldingPoint)) < 144.0f * feet * feet)
                return HELP_FLY_BALL;
        }
        if (player->IsInfieldSlot() && time < mLowWallTime) {
            COORD3 ballPosition = ball->mPosition;
            float from = 0.2f;
            float runTo = gGroundRunHelpTime;
            float to = gGroundHelpTime;
            const float left = mLowWallTime - time;
            from = CLAMP(from, 0.0f, left);
            runTo = CLAMP(runTo, 0.0f, left);
            to = CLAMP(to, 0.0f, left);
            COORD3 meeting = gZeroCoord3;
            const float when = ball->FindNearestTime(position, from, runTo, &meeting, 0);
            const float ballWay = FlatDistanceSquared(meeting, ballPosition);
            const float way = FlatDistanceSquared(meeting, position);
            float feet = gGroundHelpFeet;
            float runFeet = gGroundRunHelpFeet;
            COORD3 later = gZeroCoord3;
            float part = 1.0f;
            if (when > from && when < runTo) {
                later = ball->GetPositionAfter(from + gGroundHelpLater * runTo);
                later.y = 0.0f;
                const float laterWay = Sqrt(FlatDistanceSquared(later, ballPosition));
                if (laterWay > 0.0f) {
                    part = Sqrt(ballWay) / laterWay;
                    part = CLAMP(part, 0.0f, 1.0f);
                }
            }
            runFeet *= part;
            feet = MIN(runFeet, feet);
            if (mIsStrafing) {
                feet += gGroundHelpExtraFeet;
                runFeet += gGroundHelpExtraFeet;
            }
            bool runsIn = false;
            if (mHasHeading && mHasRun) {
                const float homeHeading = GetHeading(Subtract(gZeroCoord3, position));
                const float turn = AngleBetween(mHeading, homeHeading);
                runsIn = Abs(turn) < 3.1415927f / 4.0f;
            }
            if (when > from && when < to && meeting.y < gGroundHelpHeight * 12.0f &&
                way < 144.0f * feet * feet && !runsIn) {
                mMeetingPoint = meeting;
                mMeetingPoint.y = 0.0f;
                mHasMeetingPoint = true;
                return HELP_GROUND_BALL;
            }
            if (when > from && when < runTo && meeting.y < gGroundHelpHeight * 12.0f &&
                way < 144.0f * runFeet * runFeet && !runsIn) {
                mMeetingPoint = meeting;
                mMeetingPoint.y = 0.0f;
                mHasMeetingPoint = true;
                return HELP_GROUND_BALL_RUN;
            }
        }
    }
    return HELP_NONE;
}

// Whether the fielder is to cover a base: the runner is by one, the fielder is within ten feet of
// it and stands in the way.
int cUserPickupBallGoal::GetCoverHelp(cPlayer* player)
{
    if (mRunner) {
        COORD3 position = player->GetGroundPosition();
        int side;
        float distance;
        if (FindBaseWithRunner(player, mRunner, &mBase, &side, &distance) &&
            distance < 120.0f * 120.0f && !IsClearOfBase(mBase, &position, side, &mBaseCorner))
            return HELP_COVER_BASE;
    }
    return HELP_NONE;
}

// Picks the mode for the speed the user asks for and the help the goal gives. A fielder under a fly
// ball stays there unless they run flat out, and the stick must rest for a moment before one who
// runs stops.
int cUserPickupBallGoal::ChooseMode(cPlayer* player, float speed, int mode)
{
    int next = PICKUP_STAND;
    const float walkSpeed = player->GetWalkSpeed();
    const float fullSpeed = player->mFloat72C;
    if (speed > walkSpeed) {
        if (mHelp == HELP_FLY_BALL || mHelp == HELP_WALL) {
            // One who stays keeps staying in these modes, which sets the flag that is set already.
            if (mStaysUnderBall &&
                (mode == PICKUP_FACE_HOME || mode == PICKUP_FACE_SECOND || mode == PICKUP_RUN))
                mStaysUnderBall = true;
            else if (mode == PICKUP_STAND || mode == PICKUP_TURN)
                mStaysUnderBall = true;
            else
                mStaysUnderBall = false;
        } else {
            mStaysUnderBall = false;
        }
        switch (mHelp) {
        case HELP_FLY_BALL:
            next = PICKUP_FACE_HOME;
            if (!GetMovementRequestScene(this)->mBackend->mSettings->mUnk188) {
                if (mStaysUnderBall) {
                    if (speed > gLeaveBallFullSpeed * fullSpeed)
                        next = PICKUP_RUN;
                } else if (mode == PICKUP_RUN && speed > gLeaveBallSpeed * fullSpeed) {
                    next = PICKUP_RUN;
                }
            }
            break;
        case HELP_WALL:
            next = PICKUP_FACE_SECOND;
            if (mStaysUnderBall) {
                if (speed > gLeaveBallFullSpeed * fullSpeed)
                    next = PICKUP_RUN;
            } else if (mode == PICKUP_RUN && speed > gLeaveBallSpeed * fullSpeed) {
                next = PICKUP_RUN;
            }
            break;
        case HELP_COVER_BASE:
            next = PICKUP_FACE_RUNNER;
            break;
        case HELP_GROUND_BALL:
            switch (mode) {
            case PICKUP_STAND:
            case PICKUP_TURN:
            case PICKUP_FACE_HOME_LOW:
                next = PICKUP_FACE_HOME_LOW;
                break;
            case PICKUP_RUN:
            default:
                next = mode;
                break;
            }
            break;
        case HELP_GROUND_BALL_RUN:
            switch (mode) {
            case PICKUP_STAND:
            case PICKUP_TURN:
            case PICKUP_STRAFE:
            case PICKUP_FACE_HOME_LOW:
                next = PICKUP_STRAFE;
                break;
            case PICKUP_RUN:
            default:
                next = mode;
                break;
            }
            break;
        default:
            next = PICKUP_RUN;
            break;
        }
        mStopFrames = -1;
    } else {
        switch (mode) {
        case PICKUP_RUN:
        case PICKUP_STRAFE:
            if (mStopFrames == -1) {
                mStopFrames = gStopFrames;
                next = mode;
            } else if (mStopFrames != 0) {
                mStopFrames--;
                next = mode;
            }
            break;
        case PICKUP_FACE_HOME:
        case PICKUP_FACE_SECOND:
        case PICKUP_FACE_RUNNER:
        case PICKUP_COVER_BASE:
        case PICKUP_FACE_HOME_LOW:
            break;
        default:
            next = mode;
            break;
        }
        if (next == PICKUP_STAND && mHelp == HELP_COVER_BASE)
            next = PICKUP_COVER_BASE;
    }
    if (gDisableNewUserControlLocomotion && next == PICKUP_STRAFE)
        next = PICKUP_RUN;
    if (gGoalDebugOptionOne && next == PICKUP_RUN)
        next = PICKUP_STRAFE;
    return next;
}

// Returns zero when the user does not say how fast to run.
float cUserPickupBallGoal::GetRunSpeed(cPlayer* player)
{
    float speed = 0.0f;
    if (mHasRunSpeedScale)
        speed = player->GetScaledRunSpeed(mRunSpeedScale);
    return speed;
}

// Turns the fielder's head to a ball between 5 and 80 feet away, and lets go of one that is nearer
// or further.
void cUserPickupBallGoal::LookAtBall(cPlayer* player, cBallActor* ball)
{
    if (player && ball) {
        COORD3 position = player->GetGroundPosition();
        COORD3 ballPosition = ball->mPosition;
        const float distance = DistanceSquared(position, ballPosition);
        if (distance > 60.0f * 60.0f && distance < 960.0f * 960.0f) {
            player->SetWatchingBall(1);
            player->LookAtBall(0.2f, 1);
        } else if (player->mWatchingBall) {
            player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
            player->SetWatchingBall(0);
        }
    }
}

// Turns the fielder's head to a runner more than 5 feet away.
void cUserPickupBallGoal::LookAtRunner(cPlayer* player, cPlayer* runner)
{
    if (player && runner) {
        COORD3 away = Subtract(player->GetPosition(), runner->GetPosition());
        if (DotProduct(away, away) > 60.0f * 60.0f) {
            player->SetWatchingBall(1);
            player->LookAt(runner, 0.2f, 0, 0);
        } else if (player->mWatchingBall) {
            player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
            player->SetWatchingBall(0);
        }
    }
}

// Gives the points of the move being made, and leaves the choice of the next one open.
void cUserPickupBallGoal::SelectMovement(cPlayer*, cChooseTarget* target, int, float,
                                         COORD3* points, int* selection, int pointCount)
{
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 0;
}

// Takes over what the user asks for from a new goal of this kind, so that this one can go on.
bool cUserPickupBallGoal::CopyOverrides(const cUserPickupBallGoal* other)
{
    if (other) {
        mHeading = other->mHeading;
        mRunner = other->mRunner;
        mHasHeading = other->mHasHeading;
        mRunSpeedScale = other->mHasRunSpeedScale ? other->mRunSpeedScale : -1.0f;
        mHasRunSpeedScale = other->mHasRunSpeedScale;
        mStickPickup = other->mStickPickup;
        return true;
    }
    return false;
}

// The speed of the turn that a run starts with, as a play rate.
float cUserPickupBallGoal::GetTurnPlayRate(const cPlayer* player)
{
    float rate = 1.5f;
    float slowRate = 0.8f;
    return !player->mFlag71C_2000 ? rate : slowRate;
}
