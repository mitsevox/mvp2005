#include "common/animation/catchgoal.h"
#include "common/animation/animtimecache.h"
#include "common/animation/chooser.h"
#include "common/animation/matrixchooser.h"
#include "common/clamp.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "eagl/transform.h"
#include "gamelib/animlib/animgraph.h"
#include "common/render/debugtext.h"

extern "C" {
cPlayer* GetMovementRequestOwner(const cMovementRequest* request);
cTPScene* GetMovementRequestScene(cMovementRequest* request);
}

// The kept glove positions of one group of catch animations.
struct cCatchPointList {
    cCatchPoint mPoints[25];    // 0x00
    unsigned char mCount;       // 0x96
    unsigned int mLoaded : 1;   // 0x97
};

extern cCatchPointList gCatchPoints[];
extern unsigned int lbl_806242B0;
extern unsigned int lbl_806242B4;
extern bool gBobbleHitBallActive;
extern bool gDropHitBallActive;
extern int gAlwaysBobbleActive;
extern int gAlwaysDropActive;
extern int gNeverBobbleActive;
extern int gNeverDropActive;
extern float lbl_8061E6C8;
extern float lbl_8061E6CC;
extern float lbl_8061E6D0;
// A hit ball that comes within this long of the glove, this near, is caught without a step.
extern float gCatchStayTime;             // in seconds: 0.15
extern float gCatchStayDistanceSquared;  // in inches: 48 squared
// How fast a fielder has to get to the wall for its fast catches, in inches a second.
extern float gWallLeapFastSpeed;         // 160
extern float gWallFastSpeed;             // 160
extern float lbl_8061E6E4;
extern float lbl_8061E6E8;
extern float lbl_8061E6EC;
extern float lbl_8061E6F0;
extern float lbl_8061E6F4;
extern float lbl_8061E6F8;
extern float lbl_8061E6FC;
extern const COORD3 gNoCoords;

// Clears the request for a new catch.
void cCatchGoal::Reset()
{
    mEvent = 4;
    mHasTime = 0;
    mUseAnimation = 0;
    mAnimation = kCatchUnset;
    mCatchMode = kCatchModeUnset;
    mTime = 0.0f;
    mTimeLeft = 0.0f;
    mUnk88 = 0.0f;
    mDriftZ = 0.0f;
    mDriftX = 0.0f;
    mFlag9 = 0;
    mStartTime = 0.0f;
    mUnk9C = -1;
    mUnkA0 = -1;
    mTargetPoint = gZeroCoord3;
    mUseTargetPoint = 0;
    mFlag23 = 0;
    mFlag22 = 0;
    mFlag21 = 0;
    mWallNormal = gZeroCoord3;
    mWallPoint = gZeroCoord3;
    mLeapsAtWall = 0;
    mAtWall = 0;
    mFlag18 = 0;
    mFlag14 = 0;
    mFlag13 = 0;
    mFlag17 = 0;
    mUnk94 = 5;
    mUnkCC = 1000.0f;
    mFlag28 = 0;
    mFlag24 = 0;
    mBallSpeed = -1.0f;
    mTimeToCatch = -1.0f;
    mRollingSpeedKind = 0;
    mHasBasePlay = 0;
    mIsNear = 0;
    mJogs = 0;
    mFlag16 = 0;
    mFlag15 = 0;
    mFlag12 = 0;
    mFlag11 = 0;
    mFlag10 = 0;
    mFlag8 = 0;
    mTimeOffset = 0.0f;
    mOffset = gZeroCoord3;
}

// Records the fielding position to use when selecting the catch animation.
cCatchGoal* cCatchGoal::SetDestination(const COORD3& destination)
{
    StoreDestination(destination);
    return this;
}

// Asks the fielder to face a direction, or against the ball's velocity when none is given. A ball
// slower than 5 miles an hour can be caught facing any way.
cCatchGoal* cCatchGoal::SetFacing(const COORD3& direction, const COORD3& ballVelocity)
{
    if (direction.x != 0.0f || direction.y != 0.0f || direction.z != 0.0f)
        SetDirection(direction);
    if (ballVelocity.x != 0.0f || ballVelocity.y != 0.0f || ballVelocity.z != 0.0f) {
        mBallSpeed = FlatLength(ballVelocity);
        if (!mHasDirection)
            SetDirection(Negate(ballVelocity));
        if (mHasDirection && Length(ballVelocity) < 88.0f)
            mHasDirection = 0;
    }
    return this;
}

// Sets the catch this many seconds from now; 0 or less leaves the time open.
cCatchGoal* cCatchGoal::SetTimeLeft(float seconds)
{
    mTimeLeft = seconds;
    if (seconds <= 0.0f) {
        mTime = 0.0f;
        mHasTime = 0;
    } else {
        mHasTime = 1;
        float now = GetMovementRequestScene(this)->GetFrameTime();
        mTime = seconds + now;
    }
    mAnimation = kCatchUnset;
    return this;
}

// Sets the scene time of the catch, in seconds.
cCatchGoal* cCatchGoal::SetTime(float time)
{
    mTime = time;
    mHasTime = 1;
    float now = GetMovementRequestScene(this)->GetFrameTime();
    mAnimation = kCatchUnset;
    mTimeLeft = time - now;
    return this;
}

// Pins the supplied selector so the catch uses it in place of normal selection.
cCatchGoal* cCatchGoal::SelectAnimation(int animation)
{
    mAnimation = animation;
    mUseAnimation = 1;
    return this;
}

// Copies the fielding caller's low bit into catch flag 16.
cCatchGoal* cCatchGoal::SetFlag16(int enabled)
{
    mFlag16 = enabled;
    return this;
}

// Copies the fielding caller's low bit into catch flag 15.
cCatchGoal* cCatchGoal::SetFlag15(int enabled)
{
    mFlag15 = enabled;
    return this;
}

// Enables the catch option tested during the animation decision.
cCatchGoal* cCatchGoal::EnableFlag12()
{
    mFlag12 = 1;
    return this;
}

// Gives the wall beside the catch, as a point on it and the way out of it, for a ball that needs a
// leap at the wall.
cCatchGoal* cCatchGoal::SetWallLeap(const COORD3& normal, const COORD3& point)
{
    mWallNormal = normal;
    mWallPoint = point;
    mLeapsAtWall = 1;
    return this;
}

// Gives the wall beside the catch in the same way, for any ball that comes down near it.
cCatchGoal* cCatchGoal::SetWall(const COORD3& normal, const COORD3& point)
{
    mWallNormal = normal;
    mWallPoint = point;
    mAtWall = 1;
    return this;
}

// Chooses the pitcher's catch of the ball that is thrown back.
cCatchGoal* cCatchGoal::SelectAnimation8()
{
    SelectAnimation(kCatchReturnedBall);
    return this;
}

// Enables the fielding option carried in catch flag 18.
cCatchGoal* cCatchGoal::EnableFlag18()
{
    mFlag18 = 1;
    return this;
}

// Chooses kind 26, or its miss when mode is 1, made standing.
cCatchGoal* cCatchGoal::Unk8027DF1C(int mode)
{
    if (mode == 1) {
        SelectAnimation(kCatch26Missed);
        mFlag12 = 1;
    } else {
        SelectAnimation(kCatch26);
    }
    mCatchMode = kCatchModeStand;
    return this;
}

// Has the ball caught standing, with the kind of catch left as it is.
void cCatchGoal::SetStanding()
{
    mCatchMode = kCatchModeStand;
}

// Selects a table point and restores the secondary request mode to its default.
cCatchGoal* cCatchGoal::Unk8027DF88(int index)
{
    mUnkA0 = index;
    mUnk9C = -1;
    mFlag14 = 1;
    return this;
}

// Sets the target point index for the secondary mode 0 request.
cCatchGoal* cCatchGoal::Unk8027DFA8(int index)
{
    mUnkA0 = index;
    mUnk9C = 0;
    return this;
}

// Supplies an explicit target point for the secondary mode 0 request.
void cCatchGoal::Unk8027DFBC(int index, const COORD3& point)
{
    mTargetPoint = point;
    mUseTargetPoint = 1;
    Unk8027DFA8(index);
}

// Sets the target point index for the secondary mode 1 request.
cCatchGoal* cCatchGoal::Unk8027E008(int index)
{
    mUnkA0 = index;
    mUnk9C = 1;
    return this;
}

// Supplies an explicit target point for the secondary mode 1 request.
void cCatchGoal::Unk8027E01C(int index, const COORD3& point)
{
    mTargetPoint = point;
    mUseTargetPoint = 1;
    Unk8027E008(index);
}

// Selects the table point and retains the secondary mode.
void cCatchGoal::SetUnkA0(int index)
{
    mUnkA0 = index;
}

// Updates the catch option selected by fielding task kind 20.
cCatchGoal* cCatchGoal::SetFlag23(int enabled)
{
    mFlag23 = enabled;
    return this;
}

// Runs the catch for a frame: chooses it, moves the fielder to it, then waits and plays it so that it
// meets the ball. Returns 1 while it goes on, 2 when the fielder misses, and 0 at the end.
int cCatchGoal::Update(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    cTPScene* scene = player->mScene;
    unsigned int kind = node->mKindId;
    float now = scene->GetFrameTime();
    COORD3 position = player->GetGroundPosition();
    cBallActor* ball = (cBallActor*)GetWatchedObject(player);
    if (mFlag10) {
        if (IsAnimationCode9Or11(player, 0) && ball) {
            COORD3 ballPosition = ball->GetPosition();
            if (!(FlatDistanceSquared(ballPosition, position)
                  > (lbl_8061E6C8 * 12.0f) * (lbl_8061E6C8 * 12.0f))) {
                UpdateMovement(player);
                return 1;
            }
        }
        mUnk0C = 1;
    }
    if (mFlag12)
        ShowDebugText(1.0f / 60.0f, 0.3f, 0.3f, "Fail To Catch Assignment");
    if (player->mHeldOffWall) {
        if (FlatDistanceSquared(player->GetPosition(), GetCatchPoint()) > 9216.0f) {
            float time = ball->FindNextEventTime(0.0f, 3);
            if (time != -1.0f) {
                COORD3 ballPosition = ball->GetPosition();
                if (ballPosition.x < 0.0f || ballPosition.z < 0.0f)
                    return 2;
            }
        }
    }
    if (mUnk0C <= 1) {
        player->SetPlayRate(-1.0f);
        if (HasFlag12() && !(mAnimation >= kCatchWallLowBall && mAnimation <= kCatchWallLow)) {
            mFlag24 = 1;
            PassUseUnk7C(1);
            PassUnk7C(player->mFloat728);
        }
        PassUnk38(mUnk38);
        PassUnk34(mUnk34);
        PassUnk40(5);
        if (!mUseAnimation) {
            ChooseCatch(player, 0);
            if (mFlag10)
                return 1;
        }
        if (mAnimation != kCatchReturnedBall && ball) {
            player->SetWatchingBall(1);
            player->LookAtBall(0.2f, 1);
        }
        if (mRollingSpeedKind == 1)
            mFlag24 = 1;
        if (!mFlag11)
            SetChooserValues(player, 0);
        unsigned int key = GetEventKey(mEvent);
        unsigned int state = GetState(mAnimation, player, 0, 0, 0, 0);
        cAnimationState start;
        start.mFlags = cAnimationState::kHasTime | cAnimationState::kHasKind;
        start.mKindId = state;
        start.mTime = 0.0f;
        float time = 0.0f;
        node->PlayAhead(&start, state, key, &time, 0);
        mTimeToCatch = time;
    }
    if (mHasTime && mTimeToCatch >= 0.0f)
        mStartTime = GetCombinedTime() - mTimeToCatch;
    else
        mStartTime = now;
    if (mUnk0C <= 2) {
        if (!mFlag28) {
            if (!UpdateMovement(player))
                return 1;
            mFlag28 = 1;
        }
        if (!mFlag11)
            SetChooserValues(player, 0);
        SetReachPoints(mAnimation, player);
        if (mCatchMode == kCatchModeWait) {
            if (mAnimation != kCatch12 && mAnimation != kCatch13 && kind != 0xEA68D008
                && kind != 0xBC3E4517 && kind != 0xC80F9D36 && kind != 0x71D2D816
                && kind != 0x3DDC9B73 && kind != 0xBC0E62EC && kind != 0xA32A6AB4) {
                node->StartState(0xA32A6AB4, 0.0f, 0);
                return 1;
            }
            if (!CheckFacing(player))
                return 1;
        }
    }
    unsigned int first = 0;
    unsigned int second = 0;
    unsigned int before = 0;
    unsigned int state = GetState(mAnimation, player, 0, &first, &second, &before);
    mTimeToCatch = GetTimeToEvent(player, state);
    if (mHasTime && mUnk0C <= 2) {
        float rate = GetRateNeeded(player, now);
        if (ChangeCatch(player, rate) != 0.0f) {
            state = GetState(mAnimation, player, 0, &first, &second, &before);
            mTimeToCatch = GetTimeToEvent(player, state);
        }
    }
    RaiseUnk0C(3);
    float left = 0.0f;
    if (mHasTime)
        left = GetCombinedTime() - now;
    else
        left = mTimeToCatch;
    if (mAnimation == kCatchAtBase)
        PlayAtBase(player, kind, left);
    if (node->mKindId == state)
        RaiseUnk0C(4);
    if (mUnk0C <= 3) {
        switch (mAnimation) {
        case kCatchAtBase:
        case kCatchPitch:
        case kCatchPitch3:
        case kCatchPitch4:
        case kCatchPitchBlock:
        case kCatchPitch6:
        case kCatchPitch7:
        case kCatchStanding:
        case kCatchStandingFast:
        case kCatch12:
        case kCatch13:
            if (FinishStep(player, kind))
                return 1;
            if (now < mStartTime) {
                PlayWaiting(player, kind);
                return 1;
            }
            break;
        }
    }
    if (before)
        state = before;
    else if (node->mUnk83C != state)
        SetHoldRunner(player);
    node->SetState(state, false, 0);
    if (kind != state && kind != first && kind != second)
        return 1;
    if (mHasTime) {
        float rate = GetRateNeeded(player, now);
        float limited = LimitPlayRate(player, rate);
        player->SetPlayRate(limited);
        if (rate > limited * 2.0f)
            mFlag8 = 1;
        else
            mFlag8 = 0;
    }
    if (HasFlag12())
        player->Unk802456C8(2.0f, 1, this);
    else
        player->Unk802456C8(2.0f, 0, this);
    RaiseUnk0C(4);
    if (player->mSlot != kSlotBullpenCatcher && scene->mBall->mAction == BALL_HIT) {
        switch (mAnimation) {
        case kCatchPitch:
        case kCatchPitch3:
        case kCatchPitch4:
        case kCatchPitchBlock:
        case kCatchPitch6:
        case kCatchPitch7:
            player->Unk802456C8(2.0f, 1, 0);
            return 0;
        }
    }
    if (mTimeToCatch <= 0.0f) {
        player->SetPlayRate(-1.0f);
        if (HasFlag12())
            return 2;
        return 0;
    }
    return 1;
}

// Moves the fielder towards the catch. Returns 1 when no move is left, or the catch being played
// has the move in it.
int cCatchGoal::UpdateMovement(cPlayer* player)
{
    if (mFlag10 && !mMovement->mHasDestination)
        return 0;
    cGoalMovement* movement = mMovement;
    if (movement->mHasDestination) {
        unsigned int kind = player->mNodes618[0]->mKindId;
        if ((mAnimation >= kCatchPitch && mAnimation <= kCatchPitchBlock)
            || mAnimation == kCatchPitch7 || mAnimation == kCatchPitch6
            || mAnimation == kCatchReturnedBall || mAnimation == kCatch12
            || mAnimation == kCatch13 || mAnimation == kCatch26 || mAnimation == kCatch26Missed)
            return 1;
        if (mAnimation == kCatchAtBase
            && (kind == 0xA84A0C58 || kind == 0xFA52B1B5 || kind == 0x7942CA79
                || kind == 0xF90D27A1 || kind == 0xCA50EF74 || kind == 0x9FE2E6D1))
            return 1;
        if (movement->Update(player) == 1)
            return 0;
    }
    return 1;
}

// Gives the player the points an animation reaches for: the base and the ball for a catch at a
// base, else the ball alone. A height of -1000 is no point.
void cCatchGoal::SetReachPoints(int animation, cPlayer* player)
{
    switch (animation) {
    case kCatchPitch:
    case kCatchPitch3:
    case kCatchPitch6:
    case kCatchPitch7:
    case kCatchReturnedBall:
    case kCatchWallLeft:
    case kCatchWallRight:
    case kCatchWallHighLeft:
    case kCatchWallHighRight:
    case kCatchWallFastLeft:
    case kCatchWallFastRight:
    case kCatchWallLow:
        player->ClearPos93C();
        player->ClearPos948();
        break;
    case kCatchAtBase:
        player->SetPos93C(GetCatchTargetPoint());
        player->SetPos948(GetCatchTargetPoint());
        break;
    default:
        player->ClearPos948();
        if (mHasDestination) {
            if (!HasFlag12())
                player->SetPos93C(GetCatchPoint());
            else
                player->ClearPos93C();
        } else {
            player->ClearPos93C();
        }
        break;
    }
}

// Plays the wait for the ball that goes with the chosen catch, starting it over when a teammate
// comes near or leaves while the player waits under a fly ball.
void cCatchGoal::PlayWaiting(cPlayer* player, unsigned int kind)
{
    cAnimationNode* node = player->mNodes618[0];
    int wasNear = player->mRecord734.GetInt(kValue36);
    int near = 0;
    unsigned int waiting;
    switch (mAnimation) {
    case kCatchPitch:
    case kCatchPitch3:
    case kCatchPitch4:
    case kCatchPitchBlock:
    case kCatchPitch6:
    case kCatchPitch7:
        waiting = 0x63A1DF0F;
        break;
    case kCatchReturnedBall:
        waiting = 0xEA68D008;
        break;
    case kCatch12:
    case kCatch13:
        waiting = 0xEFF17291;
        break;
    case kCatchAtBase:
        if (kind == 0x7942CA79 || kind == 0xFA52B1B5 || kind == 0xA84A0C58 || kind == 0xF90D27A1)
            waiting = 0x7942CA79;
        else
            waiting = 0xFA52B1B5;
        break;
    default:
        player->mRecord734.SetInUse(kValue36, 0);
        waiting = 0xA32A6AB4;
        if (mFlag22) {
            float now = player->mScene->GetFrameTime();
            if (mStartTime - now > 0.5f) {
                near = IsTeammateNear(player, GetCatchPoint());
                player->mRecord734.SetInUse(kValue36, near);
            }
            if (IsWaitOver() || node->mUnk83C == 0x27C57C8B)
                waiting = 0x27C57C8B;
        }
        break;
    }
    node->SetState(waiting, false, 0);
    if (kind == waiting && waiting == 0xA32A6AB4 && near != wasNear)
        player->mNodes618[0]->RepeatState();
}

// Plays the end of the step the player is in, for the steps that have one. Returns whether that is
// a change.
int cCatchGoal::FinishStep(cPlayer* player, unsigned int kind)
{
    unsigned int finish = 0;
    if (kind == 0xA713FF5B || kind == 0xCA0C5FC1)
        finish = 0x67A49CBA;
    else if (kind == 0x3453C76B || kind == 0x44D39191)
        finish = 0x2D9F492A;
    if (finish) {
        player->mNodes618[0]->SetState(finish, false, 0);
        if (kind != finish)
            return 1;
    }
    return 0;
}

// How fast the catch has to play to reach the ball on time; 100 when it is too late.
float cCatchGoal::GetRateNeeded(cPlayer*, float now)
{
    float rate = 100.0f;
    float left = GetCombinedTime() - now;
    if (left > 0.0f)
        rate = mTimeToCatch / left;
    return rate;
}

// Limits how fast the catch's animation may play. A fielder who has to hurry may play it faster, and
// more so for a rolling ball.
float cCatchGoal::LimitPlayRate(cPlayer* player, float rate)
{
    float most = 1.3f;
    float least = 0.5f;
    if (!mUseAnimation) {
        switch (mCatchMode) {
        case kCatchModeStand:
        case kCatchModeRunIn:
        case kCatchModeWait:
            most = 5.0f;
            if (IsAnimationCode23Or26(player, 0))
                most = 1.3f;
            break;
        case kCatchModeRun: {
            most = 1.3f;
            float left = GetCombinedTime() - player->mScene->GetFrameTime();
            cBallActor* ball = (cBallActor*)GetWatchedObject(player);
            float speedSquared = LengthSquared(ball->GetVelocityAfter(left));
            float slow = 20.0f;
            if (speedSquared < slow * 17.6f * (slow * 17.6f)) {
                float fast = 1.7f;
                most = fast;
            }
            break;
        }
        }
    }
    if (mFlag17) {
        least = 0.05f;
        most = 5.0f;
    }
    if (mFlag24) {
        if (mCatchMode == kCatchModeRun) {
            least = CLAMP(least, 0.8f, 1.2f);
            most = CLAMP(most, 0.8f, 1.2f);
        } else {
            least = CLAMP(least, 0.8f, 1.6f);
            most = CLAMP(most, 0.8f, 1.6f);
        }
    }
    if (mAnimation == kCatch26 || mAnimation == kCatch26Missed) {
        least = 0.6f;
        most = 1.5f;
    }
    if (mUnk0C <= 3)
        least = least < 0.75f ? 0.75f : least;
    float limited = CLAMP(rate, least, most);
    return limited;
}

// Whether the fielder has to change to another catch, now that this one would have to play at the
// given rate. Returns 1 when it changed.
float cCatchGoal::ChangeCatch(cPlayer* player, float rate)
{
    bool changed = 0;
    if (mUnk0C <= 2 && IsStandingCatch()) {
        cBallActor* ball = (cBallActor*)GetWatchedObject(player);
        int giveUp = 0;
        if (mFlag12) {
            if (rate == 100.0f || ball->mPosition.y > 216.0f) {
                giveUp = 1;
            } else {
                cFielderAI* ai = player->mScene->mUnk700->mFielderAI;
                float time = ai->GetSelectedFielderTime();
                if (time > 0.0f && time < GetCombinedTime() - 0.15f) {
                    cPlayer* fielder = ai->GetSelectedFielder();
                    if (IsAnimationCode20To27(fielder, 0)) {
                        cCatchGoal* goal = fielder->mActions->GetCatch();
                        if (goal && !goal->mFlag8)
                            giveUp = 1;
                    }
                }
            }
        } else if (mCatchMode == kCatchModeStand || mCatchMode == kCatchModeWait) {
            if (rate == 100.0f && mHasDestination) {
                if (FlatDistanceSquared(ball->GetPositionAfter(0.3f), GetCatchPoint()) > 1296.0f)
                    giveUp = 1;
            }
        }
        if (giveUp) {
            if (mCatchMode == kCatchModeStand || mCatchMode == kCatchModeWait)
                mAnimation = kCatchGiveUpStanding;
            else
                mAnimation = kCatchGiveUpRunning;
            changed = 1;
        }
    }
    if (mAnimation == kCatch26 && mUnk0C <= 3 && rate > 1.5f) {
        mAnimation = kCatch26Missed;
        changed = 1;
        mFlag12 = 1;
    }
    return changed;
}

// Turns a fielder who waits at a base towards the ball, and speeds up the step to the base when the
// ball is due sooner.
void cCatchGoal::PlayAtBase(cPlayer* player, int kind, float left)
{
    int turn = 0;
    int atBase = 1;
    switch (kind) {
    case 0xCA50EF74:
    case 0x9FE2E6D1:
        if (mUnk0C <= 3)
            turn = 1;
        break;
    case 0x7942CA79:
        turn = 1;
        break;
    case 0xFA52B1B5:
    case 0xF90D27A1:
        turn = 0;
        break;
    default:
        atBase = 0;
        break;
    }
    if (atBase)
        player->mInt938 = 1;
    if (turn) {
        float side = 0.0f;
        if (player->Unk80256AC4())
            side = -side;
        float wanted = atan2f(mDirection.x, mDirection.z) - side;
        float heading = player->mNodes618[0]->GetHeading();
        float angle = AngleBetween(wanted, heading);
        player->TurnBy(angle * 0.2f, 5);
    }
    if ((kind == 0xA84A0C58 || kind == 0xFA52B1B5 || kind == 0xF90D27A1) && left > 0.0f) {
        float at = player->mNodes618[0]->GetAnimationTime(0);
        float step = lbl_8061E6CC * (1.0f - at);
        float rate = (mTimeToCatch + step) / left;
        if (rate > 0.0f)
            rate = CLAMP(rate, 1.0f, 5.0f);
        else
            rate = 5.0f;
        player->SetPlayRate(rate);
    }
}

// Plans the catch: the run to it, then its animation up to the event. Gives the points the player
// passes, and moves the target on to where and when it ends.
void cCatchGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                COORD3* points, int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    cAnimationNode* node = player->mNodes618[0];
    if ((mCatchMode == kCatchModeUnset || mAnimation == kCatchUnset) && !mUseAnimation) {
        ChooseCatch(player, target);
        if (mFlag10 && mMovement->mHasDestination) {
            mMovement->SelectMovement(player, target, 1, -1.0f, 0, 0, 0);
            ChooseCatch(player, target);
        }
    }
    if (mHasDestination) {
        switch (mAnimation) {
        case kCatchUnset:
        case kCatchPitch:
        case kCatchPitch3:
        case kCatchPitch4:
        case kCatchPitchBlock:
        case kCatchPitch6:
        case kCatchPitch7:
        case kCatchReturnedBall:
        case kCatch12:
        case kCatch13:
        case kCatch26:
        case kCatch26Missed:
            break;
        default:
            if (mUnk0C <= 3 && mMovement->mHasDestination)
                mMovement->SelectMovement(player, target, 1, time, points, selection, pointCount);
            break;
        }
    }
    unsigned int before = 0;
    unsigned int state = GetState(mAnimation, player, target, 0, 0, &before);
    unsigned int key = GetEventKey(event);
    if (!mFlag11)
        SetChooserValues(player, target);
    float left = 0.0f;
    if (before)
        node->PlayAhead(target, before, lbl_806242B4, &left, 2);
    else
        node->PlayAhead(target, state, lbl_806242B0, &left, 2);
    target->AddPlanTime(left);
    if (!mFlag11)
        SetChooserValues(player, target);
    int flags = 0;
    left = 0.0f;
    if (time >= 0.0f) {
        left = time - target->mPlanTime;
        if (left <= 0.0f) {
            target->EndAt(time);
            return;
        }
        flags = 0x20;
    }
    if (points) {
        int isFirst = selection[1] == lbl_8061EC9C[0];
        int result = node->PlayAhead(target, state, key, &left, pointCount, selection, points, 0,
                                     0, flags | 2);
        if (!(result & cAnimationNode::kReached)) {
            if (result & 1) {
                if (isFirst) {
                    points[0] = target->GetPoint();
                    points[1] = gZeroCoord3;
                    points[1].y = -1000.0f;
                }
                for (int i = 0; i < pointCount; i++)
                    points[i] = target->GetPoint();
                points[0].y = player->mAppearance.mHeight * 0.5f;
            }
        }
    } else {
        node->PlayAhead(target, state, key, &left, flags | 2);
    }
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
}

// The animation event behind an event number, as this goal plays it.
unsigned int cCatchGoal::GetEventKey(int event)
{
    unsigned int key = 0;
    switch (event) {
    case 2:
        key = lbl_806242B4;
        break;
    case 4:
        if (mAnimation == kCatchGiveUpRunning || mAnimation == kCatchGiveUpStanding)
            key = lbl_806242B4;
        else
            key = 0x971949A6;
        break;
    case 5:
        key = 0x8BF0ACA6;
        break;
    }
    return key;
}

// Whether a catch at chest height or above is within 45 degrees of straight behind the player.
int cCatchGoal::IsCatchBehind(cPlayer* player)
{
    float height = player->mRecord734.Get(kValue06);
    if (height > player->mModelScaleFactor * 54.0f) {
        float direction = player->mRecord734.Get(kValueCatchDirection);
        if (Abs(AngleBetween(direction, 3.1415927f)) < 0.7853982f)
            return 1;
    }
    return 0;
}

// Whether a low catch is within 45 degrees of straight ahead.
int cCatchGoal::IsLowCatchAhead(cPlayer* player)
{
    if (mFlag21) {
        float direction = player->mRecord734.Get(kValueCatchDirection);
        if (Abs(AngleBetween(direction, 0.0f)) < 0.7853982f)
            return 1;
    }
    return 0;
}

// The animation state that plays a kind of catch. Also gives up to two states that can stand in for
// it, and the one that comes before a catch at a base.
unsigned int cCatchGoal::GetState(int animation, cPlayer* player, cChooseTarget* target,
                                  unsigned int* first, unsigned int* second,
                                  unsigned int* before)
{
    if (first)
        *first = 0;
    if (second)
        *second = 0;
    if (before)
        *before = 0;
    unsigned int state = 0;
    switch (animation) {
    case kCatchPitch:
        state = 0xC3FB7E21;
        break;
    case kCatchPitch4:
        state = 0xA6AB0423;
        break;
    case kCatchPitchBlock:
        state = 0x4F2E6ABF;
        break;
    case kCatchPitch3:
    case kCatchPitch7:
        state = 0x1ECB2BD1;
        break;
    case kCatchPitch6:
        state = 0x79178480;
        break;
    case kCatchReturnedBall:
        state = 0xDFD22D1E;
        break;
    case kCatch12:
    case kCatch13:
        state = 0x6BCA31A3;
        if (first)
            *first = 0x16979C09;
        break;
    case kCatch26:
        state = 0xBEE24601;
        break;
    case kCatch26Missed:
        state = 0x52D3659D;
        break;
    case kCatchStanding:
        if (mFlag22) {
            state = 0x6AF29396;
            if (first)
                *first = 0x6E278C48;
        } else {
            if (mFlag14)
                state = 0x4EEBDCEC;
            else if (mFlag13)
                state = 0x193EE819;
            else
                state = 0x4901B7BC;
            if (first)
                *first = 0xC96D745B;
            if (second)
                *second = 0x7133B4CB;
        }
        break;
    case kCatchStandingFast:
        state = 0x5112B944;
        if (first)
            *first = 0x7133B4CB;
        break;
    case kCatchAtBase: {
        switch (mUnk9C) {
        case 0:
            state = 0xCA50EF74;
            break;
        case 1:
            state = 0x9FE2E6D1;
            break;
        }
        unsigned int kind = 0;
        GetStart(player, target, 0, 0, 0, 0, &kind, 0);
        if (kind != 0xFA52B1B5 && kind != 0x7942CA79 && kind != 0xA84A0C58 && kind != 0xCA50EF74
            && kind != 0x9FE2E6D1) {
            if (before)
                *before = 0xFA52B1B5;
        }
        if (kind == 0xF90D27A1) {
            if (before)
                *before = 0x7942CA79;
        }
        break;
    }
    case 11:
        if (mFlag17)
            state = 0x5B23BCCF;
        else if (mRollingSpeedKind == 1)
            state = 0xB9FDE5E3;
        else if (IsDropped())
            state = 0x1A9F719F;
        else if (IsAtChest())
            state = 0xF29EEF5B;
        else if (mIsNear)
            state = IsCatchBehind(player) ? 0xCEE1666C : 0xDDC7F61B;
        else
            state = 0x6545C691;
        break;
    case 14:
        state = IsLowCatchAhead(player) ? 0x97DAA625 : 0xFBBC2A99;
        break;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        state = 0x51A70327;
        break;
    case 24:
        state = 0xF9DA57CC;
        break;
    case 25:
        state = 0xEA68D008;
        break;
    default:
        state = 0x6545C691;
        break;
    }
    return state;
}

// Seconds until the goal's event if this state plays now, with the state that has to come first.
float cCatchGoal::GetTimeToEvent(cPlayer* player, unsigned int state)
{
    cAnimationNode* node = player->mNodes618[0];
    float time = 0.0f;
    float before = 0.0f;
    cAnimationState start;
    start.mFlags = 0;
    if (mAnimation == kCatchAtBase) {
        unsigned int kind = node->mKindId;
        if (kind != 0x7942CA79 && kind != 0xCA50EF74 && kind != 0x9FE2E6D1 && kind != 0xA84A0C58
            && kind != 0xF90D27A1)
            node->PlayAhead(&start, 0xFA52B1B5, lbl_806242B4, &before, 0);
    } else if (mAnimation == kCatchReturnedBall) {
        if (node->mKindId == 0x225A007B)
            node->PlayAhead(&start, 0x225A007B, lbl_806242B4, &before, 0);
    }
    node->PlayAhead(&start, state, GetEventKey(mEvent), &time, 0);
    time += before;
    return time;
}

// Works the catch out, and once more when the first answer moved it.
void cCatchGoal::Plan(cPlayer* player, cChooseTarget* target, cChooseTarget* start)
{
    SetChooserValues(player, start);
    if (MeetBall(player, target)) {
        SetChooserValues(player, start);
        MeetBall(player, target);
    }
}

// Gives the choosers and the time cache what they need to pick the animation of the catch: its
// direction and height, how fast the player moves, and whether the ball is bobbled or dropped.
void cCatchGoal::SetChooserValues(cPlayer* player, cChooseTarget* target)
{
    cTPScene* scene = player->mScene;
    if (player->mSlot == 1)
        player->mRecord734.SetInUse(kValue48, 1);
    int inPlace = 0;
    if (mCatchMode == kCatchModeRun && IsBobbled())
        inPlace = 1;
    mTimeCache->ClearParameters();
    float direction = 0.0f;
    float facing = 0.0f;
    if (mHasDirection && mHasDestination && (mBallSpeed == -1.0f || mBallSpeed > 88.0f)) {
        COORD3 position = gZeroCoord3;
        GetStart(player, target, &position, 0, 0, 0, 0, 0);
        COORD3 way = Subtract(GetCatchPoint(), position);
        direction = AngleBetween(Heading(GetDirection()), Heading(way));
        facing = AngleBetween(direction, Heading(way));
        if (mCatchMode == kCatchModeRun && Abs(direction) > 0.7853982f)
            inPlace = 1;
    }
    player->mRecord734.SetValue(kValueCatchDirection, direction);
    mTimeCache->AddParameter(direction, 3.1415927f, -3.1415927f);
    player->mRecord734.SetValue(kValueMedDistDirection, facing);
    mTimeCache->AddParameter(facing, 3.1415927f, -3.1415927f);
    float turn = 0.0f;
    float heading;
    float speed;
    GetStart(player, target, 0, &heading, &speed, 0, 0, 0);
    if (mHasDirection) {
        float wanted = atan2f(mDirection.x, mDirection.z);
        turn = AngleBetween(heading, wanted);
    }
    player->mRecord734.SetValue(kValue19, turn);
    mTimeCache->AddParameter(turn, 3.1415927f, -3.1415927f);
    player->mRecord734.SetValue(kValue23, speed);
    mTimeCache->AddParameter(speed, 393.7008f, 0.0f);
    player->mRecord734.SetValue(kValue46, -1000.0f);
    player->mRecord734.SetValue(kValue47, -1000.0f);
    if (mHasBasePlay && UsesThrowSpot()) {
        COORD2 spot = GetThrowSpot(mBasePlay.mUnk20, mBasePlay.mUnk24, mBasePlay.mUnk28,
                                   mBasePlay.mUnk2C);
        if (mBasePlay.mUnk20 != 7) {
            player->mRecord734.SetValue(kValue46, spot.x);
            mTimeCache->AddParameter(spot.x, 2.0f, -2.0f);
        }
        player->mRecord734.SetValue(kValue47, spot.y);
        mTimeCache->AddParameter(spot.y, 2.0f, -2.0f);
        SetCacheAnimation(player, target);
        mFlag11 = 1;
    } else {
        if (inPlace)
            mUnk88 = 0.0f;
        else if (mFlag9 && mCatchMode != kCatchModeRun)
            mUnk88 = mDriftZ;
        else
            mUnk88 = GetSideStep(player, target);
        player->mRecord734.SetValue(kValue07, mUnk88);
        mTimeCache->AddParameter(mUnk88, 120.0f, -120.0f);
        player->mRecord734.SetValue(kValue38, mDriftX);
        mTimeCache->AddParameter(mDriftX, 120.0f, -120.0f);
        float ground = 0.0f;
        float height = 60.0f;
        if (mHasDestination) {
            cStadium* stadium = scene->mStadium;
            ground = stadium->GetHeight(GetCatchPoint());
            if (player->GetSlot() == 16 || player->GetSlot() == 15)
                ground = player->mPosition.y;
            height = GetCatchPoint().y;
            if (height < 0.0f)
                height = -height;
            height -= ground;
        }
        player->mRecord734.SetValue(kValue06, height);
        mTimeCache->AddParameter(height, 120.0f, 0.0f);
        player->mRecord734.SetInUse(kValue39, mUnk94);
        mTimeCache->AddParameter((unsigned char)mUnk94);
        int kind;
        switch (mAnimation) {
        case kCatchWallLowBall:
            kind = 0;
            break;
        case kCatchWallLow:
            kind = 1;
            break;
        case kCatchWallBehind:
            kind = 10;
            break;
        case kCatchWallLeft:
            kind = 3;
            break;
        case kCatchWallRight:
            kind = 4;
            break;
        case kCatchWallHighLeft:
            kind = 5;
            break;
        case kCatchWallHighRight:
            kind = 6;
            break;
        case kCatchWallFastLeft:
            kind = 7;
            break;
        case kCatchWallFastRight:
            kind = 8;
            break;
        default:
            kind = -1;
            break;
        }
        if (kind != -1)
            player->mRecord734.SetInUse(kValue35, kind);
        mTimeCache->AddParameter((unsigned char)kind);
        int mistake = 0;
        if (IsBobbled())
            mistake = 5;
        if (IsDropped())
            mistake = 10;
        player->mRecord734.SetInUse(kValue37, mistake);
        mTimeCache->AddParameter((unsigned char)mistake);
        player->mRecord734.SetInUse(kValue41, mRollingSpeedKind);
        mTimeCache->AddParameter((unsigned char)mRollingSpeedKind);
        SetCacheAnimation(player, target);
        mFlag11 = 1;
    }
}

// Notes for the choosers whether a play at first has time to spare: the batter is more than 45 feet
// from the base.
void cCatchGoal::SetHoldRunner(cPlayer* player)
{
    player->mRecord734.SetInUse(kValue45, 0);
    if (mHasBasePlay && mBasePlay.mUnk2C == 2 && mUnkA0 == 0) {
        cTPScene* scene = player->mScene;
        int force = 0;
        if (scene->mUnk700->mRunnerAI->GetLeadingRunnerBySlot()->mSlot == 9)
            force = 1;
        else if (player->mScene->mBackend->mGame.mState->mState.GetOuts() > 1)
            force = 1;
        if (force) {
            float distance = FlatDistanceSquared(scene->GetPlayer(9)->GetGroundPosition(),
                                                 kBasePositions[0]);
            if (distance > (lbl_8061E6D0 * 12.0f) * (lbl_8061E6D0 * 12.0f))
                player->mRecord734.SetInUse(kValue45, 1);
        }
    }
}

// How far to one side of the player the ball comes, in inches, up to the longest step they have time
// for.
float cCatchGoal::GetSideStep(cPlayer* player, cChooseTarget* target)
{
    const float none = 0.0f;
    if (!mHasDestination)
        return none;
    COORD3 position = gZeroCoord3;
    float heading = 0.0f;
    GetStart(player, target, &position, &heading, 0, 0, 0, 0);
    position.y = 0.0f;
    COORD3 point = GetCatchPointOnGround();
    if (mAnimation == kCatchPitch)
        position = player->GetVec320();
    if (mCatchMode != kCatchModeRun && mHasDirection)
        heading = Heading(mDirection);
    int canStep = 0;
    switch (mAnimation) {
    case kCatchAtBase:
    case kCatchPitch:
    case kCatchPitch3:
    case kCatchPitch4:
    case kCatchPitchBlock:
    case kCatchPitch6:
    case kCatchPitch7:
    case kCatchReturnedBall:
    case kCatch12:
    case kCatch13:
    case kCatch26:
    case kCatch26Missed:
        break;
    default:
        canStep = 1;
        break;
    }
    float most = 120.0f;
    int isFielder = 1;
    if (player->mSlot == 0)
        isFielder = 0;
    if (canStep) {
        switch (mCatchMode) {
        case kCatchModeRun: {
            float distance = FlatLengthSquared(Subtract(position, GetCatchPoint()));
            if (distance > 14400.0f)
                return 0.0f;
            if (mHasDirection) {
                float way = Heading(Subtract(GetCatchPoint(), position));
                float turn = Abs(AngleBetween(Heading(mDirection), way));
                if (turn > 0.3926991f)
                    return 0.0f;
            }
            break;
        }
        case 2:
        case 3:
        case 4: {
            int isSlow = 0;
            int isFast = 0;
            int isFastest = 0;
            if (mTimeLeft > 0.0f && mBallSpeed > 176.0f) {
                float time = mTimeLeft;
                if (time <= 0.0f) {
                    isFast = 1;
                    isFastest = 1;
                } else {
                    float speed = FlatLength(Subtract(position, GetCatchPoint())) / time;
                    float slow = 50.0f;
                    float fast = 85.0f;
                    float fastest = 100.0f;
                    if (speed > slow)
                        isSlow = 1;
                    if (speed > fast)
                        isFast = 1;
                    if (isFielder && speed > fastest)
                        isFastest = 1;
                }
            }
            float near = 24.0f;
            float far = 48.0f;
            if (!isSlow)
                most = mFlag14 ? near : 0.0f;
            else if (!isFast)
                most = near;
            else if (!isFastest)
                most = far;
            break;
        }
        }
    }
    float side = 0.0f;
    if (most != 0.0f) {
        COORD3 forward = HeadingDirection(heading);
        COORD3 cross = CrossProduct(Subtract(point, position), forward);
        float distance = Length(cross) / Length(forward);
        side = distance * Sign(cross.y);
        side = CLAMP(side, -most, most);
    }
    return side;
}

// Picks 5 feet to one side, 5 to the other, or none, a third of the time each.
#line 2772 "C:/mvp2004/source/common/animation/goals/catchgoal.cpp"
float cCatchGoal::RollDrift(cTPScene* scene)
{
    float drift = 0.0f;
    float roll = scene->RandomFloat(1.0f, __FILE__, __LINE__);
    if (roll < 0.33f)
        drift = -60.0f;
    if (roll > 0.66f)
        drift = 60.0f;
    return drift;
}

// Chooses the catch from where the player will be once the animation they are in is over. A player
// in one that runs on first gets a move of 12 feet straight ahead.
void cCatchGoal::ChooseCatch(cPlayer* player, cChooseTarget* target)
{
    unsigned int kind;
    COORD3 position;
    float heading;
    GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
    cAnimationNode* node = player->mNodes618[0];
    if (IsAnimationCode13To15(player, target)) {
        float time = 0.0f;
        cChooseTarget end(player);
        node->PlayAhead(&end, kind, lbl_806242B4, &time, 0x12);
        end.SetPlanTime(time);
        end.SetAnimationCode(3);
        PlanCatch(player, &end);
        mFlag10 = 0;
    } else if (IsAnimationCode20(player, target)) {
        float time = 0.0f;
        cChooseTarget end(player);
        node->PlayAhead(&end, kind, lbl_806242B4, &time, 0x12);
        end.SetPlanTime(time);
        end.SetAnimationCode(3);
        PlanCatch(player, &end);
        mFlag10 = 0;
    } else if (!mFlag10 && IsAnimationCode24(player, target)) {
        COORD3 from = player->GetGroundPosition();
        float facing = player->mNodes618[0]->GetHeading();
        mMovement->ClearResult();
        mMovement->SetDestination(Add(from, Scale(HeadingDirection(facing), 144.0f)));
        mMovement->mUnk38 = kPaceRun;
        mMovement->mBarredModes = kModeStand | kModeTurn | kModeStep;
        mUnk0C = 1;
        mFlag10 = 1;
    } else {
        PlanCatch(player, 0);
        mFlag10 = 0;
    }
}

// Picks the kind of catch, and where and when it is made. Near the spot a catch made standing is
// planned first, farther off one on the run. When the ball leaves time to spare or not enough of
// it, the catch is planned again: at a lower pace, without the extra room, with a run in, and last
// with a wait at the spot.
void cCatchGoal::PlanCatch(cPlayer* player, cChooseTarget* target)
{
    float brisk = (player->mFloat724 + player->mFloat728) * 0.5f;
    const float near = 120.0f * 120.0f;
    float speed = 0.0f;
    float length = 0.0f;
    cChooseTarget start;
    bool reaches = false;
    bool hasPoint = false;
    COORD3 position;
    GetStart(player, target, &position, 0, 0, 0, 0, 0);
    COORD3 point = gNoCoords;
    if (mHasDestination) {
        hasPoint = true;
        point = GetCatchPoint();
    } else if (mHasBasePlay && mBasePlay.mBasePoint != gNoCoords) {
        hasPoint = true;
        point = mBasePlay.mBasePoint;
    }
    int hasDirection = mHasDirection;
    float facing = 0.0f;
    if (hasDirection)
        facing = Heading(mDirection);
    int runningPace;
    int standingPace;
    int pace;
    pace = runningPace = standingPace = mUnk38;
    float distanceSquared = 0.0f;
    if (hasPoint) {
        distanceSquared = FlatLengthSquared(Subtract(point, position));
        CheckNear(player, distanceSquared);
    }
    unsigned int standing = 0;
    unsigned int running = 0;
    GetStartKinds(&standing, &running);
    bool isFast = false;
    cTPScene* scene = player->mScene;
    float now = scene->GetFrameTime();
    cBallActor* ball = scene->mBall;
    float left = GetCombinedTime() - now;
    mRollingSpeedKind = GetRollingSpeedKind(player, ball, left);
    if (!mFlag12) {
        float fast = 440.0f * 440.0f;
        isFast = LengthSquared(ball->GetVelocityAfter(left)) > fast;
    }
    if (mUnk9C != -1) {
        // A throw to a base: the foot goes on it.
        mCatchMode = kCatchModeStand;
        mAnimation = kCatchAtBase;
        COORD3 base = GetCatchTargetPoint();
        SetStart(&start, player, target, standing, &base, 0, 0);
        Plan(player, target, &start);
        PlanRun(player, target);
        return;
    }
    ChooseHighCatch(player);
    int isOffWall = HasBallEventBeforeCatch(player);
    if (!hasPoint) {
        SetStart(&start, player, target, standing, 0, 0, 0);
        // Set and then not used: what follows is for a catch with a point.
        reaches = true;
        mAnimation = PickAnimation(mCatchMode, player, &start);
        Plan(player, target, &start);
        PlanRun(player, target);
    } else {
        if ((IsAnimationCode3_4_7Or16(player, target) || IsAnimationCode5(player, target)
             || IsAnimationCode8(player, target) || IsAnimationCode20(player, target))
            && distanceSquared < near) {
            mCatchMode = kCatchModeStand;
            SetStart(&start, player, target, standing, 0, 0, 0);
            mAnimation = PickAnimation(mCatchMode, player, &start);
            Plan(player, target, &start);
            reaches = PlanRun(player, target);
            float runSquared =
                FlatLengthSquared(Subtract(mMovement->GetDestination(), position));
            // More than seven feet to go is a run, whatever the plan said.
            if (runSquared > 84.0f * 84.0f)
                reaches = false;
            else if (standingPace <= kPaceSprint)
                reaches = true;
        }
        if (!reaches) {
            mCatchMode = kCatchModeRun;
            SetStart(&start, player, target, running, 0, 0, 0);
            mAnimation = PickAnimation(mCatchMode, player, &start);
            Plan(player, target, &start);
            reaches = PlanRun(player, target);
        }
    }
    if (mHasTime && hasPoint) {
        if (mCatchMode == kCatchModeStand) {
            speed = mMovement->CalculateMovementSpeed(player, target, standingPace, &length);
            // At the highest pace there may be no hurry after all: the same catch at a sprint.
            if (standingPace == kPaceAllOut
                && (IsTooFast(player, speed, length, target, 0) || !reaches)) {
                mCatchMode = kCatchModeStand;
                pace = kPaceSprint;
                mUnk3C = pace;
                SetStart(&start, player, target, standing, 0, 0, 0);
                mAnimation = PickAnimation(mCatchMode, player, &start);
                Plan(player, target, &start);
                reaches = PlanRun(player, target);
                speed = mMovement->CalculateMovementSpeed(player, target, pace, 0);
            }
            // They would not be there in time to stand: catch it on the run.
            if (distanceSquared > near
                && IsTooSlow(player, speed, length, target, position, point, facing, hasDirection,
                             mJogs)) {
                mCatchMode = kCatchModeRun;
                SetStart(&start, player, target, running, 0, 0, 0);
                mAnimation = PickAnimation(mCatchMode, player, &start);
                Plan(player, target, &start);
                reaches = PlanRun(player, target);
            }
        }
        if (mCatchMode == kCatchModeRun) {
            speed = mMovement->CalculateMovementSpeed(player, target, runningPace, &length);
            if (runningPace == kPaceAllOut) {
                SetStart(&start, player, target, running, 0, 0, 0);
                mAnimation = PickAnimation(mCatchMode, player, &start);
                Plan(player, target, &start);
                reaches = PlanRun(player, target);
                speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
                if (!reaches || IsTooFast(player, speed, length, target, 0)) {
                    mCatchMode = kCatchModeRun;
                    pace = kPaceSprint;
                    mUnk3C = pace;
                    mUnk94 = 10;
                    SetStart(&start, player, target, running, 0, 0, 0);
                    mAnimation = PickAnimation(mCatchMode, player, &start);
                    Plan(player, target, &start);
                    reaches = PlanRun(player, target);
                    speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
                }
            }
            // Too close for the animation's step: plan it without the extra room.
            if (!reaches && mUnk94) {
                mUnk94 = 0;
                mCatchMode = kCatchModeRun;
                SetStart(&start, player, target, running, 0, 0, 0);
                mAnimation = PickAnimation(mCatchMode, player, &start);
                Plan(player, target, &start);
                reaches = PlanRun(player, target);
                speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
            }
            // A ball faster than 25 miles an hour that they are late for.
            if (isFast && reaches
                && IsTooSlow(player, speed, length, target, position, point, facing, hasDirection,
                             mJogs)
                && runningPace <= kPaceSprint) {
                mCatchMode = kCatchModeRun;
                pace = kPaceSprint;
                mUnk3C = pace;
                mUnk94 = 10;
                SetStart(&start, player, target, running, 0, 0, 0);
                mAnimation = PickAnimation(mCatchMode, player, &start);
                Plan(player, target, &start);
                reaches = PlanRun(player, target);
                speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
            }
            // They would be there early: run in, at a run, at a jog or from standing, as the time
            // allows.
            if (!reaches || (!isOffWall && IsTooFast(player, speed, length, target, 0))) {
                float way = Heading(Subtract(point, position));
                float startSpeed = player->mFloat728;
                pace = kPaceSprint;
                mUnk3C = pace;
                mCatchMode = kCatchModeRunIn;
                SetStart(&start, player, target, running, &point, &way, &startSpeed);
                mAnimation = PickAnimation(mCatchMode, player, &start);
                Plan(player, target, &start);
                reaches = PlanRun(player, target);
                speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
                if (speed < brisk) {
                    startSpeed = player->mFloat724;
                    SetStart(&start, player, target, running, &point, &way, &startSpeed);
                    mAnimation = PickAnimation(mCatchMode, player, &start);
                    Plan(player, target, &start);
                    reaches = PlanRun(player, target);
                    speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
                } else if (IsTooSlow(player, speed, length, target, position, point, facing,
                                     hasDirection, mJogs)) {
                    startSpeed = 0.0f;
                    SetStart(&start, player, target, running, &point, &way, &startSpeed);
                    mAnimation = PickAnimation(mCatchMode, player, &start);
                    Plan(player, target, &start);
                    reaches = PlanRun(player, target);
                    speed = mMovement->CalculateMovementSpeed(player, target, pace, &length);
                }
                mMovement->SetUnk78(player->mFloat728);
                if (!reaches
                    || IsTooSlow(player, speed, length, target, position, point, facing,
                                 hasDirection, mJogs)) {
                    // Back to the run, which stays when it has less than half a second to lose or
                    // ends at the wall.
                    pace = runningPace;
                    mCatchMode = kCatchModeRun;
                    if (pace == kPaceAllOut)
                        pace = kPaceSprint;
                    mUnk3C = pace;
                    bool isSet = false;
                    SetStart(&start, player, target, running, 0, 0, 0);
                    mAnimation = PickAnimation(mCatchMode, player, &start);
                    Plan(player, target, &start);
                    reaches = PlanRun(player, target);
                    mMovement->SetUnk78(-1.0f);
                    speed = mMovement->CalculateMovementSpeed(player, target, kPaceSprint, &length);
                    if (reaches
                        && (IsAnimationCode3_4_7Or16(player, 0) || IsAnimationCode20(player, 0)
                            || IsAnimationCode28(player, 0))
                        && length > 0.0f) {
                        float needed = length / speed;
                        float fastest = length / player->mFloat728;
                        float spare = needed - fastest;
                        float most = 0.5f;
                        if (spare < most) {
                            mMovement->SetSetOffTime(0.0f);
                            isSet = true;
                        }
                    }
                    if (mAnimation >= kCatchWallLowBall && mAnimation <= kCatchWallLow)
                        isSet = true;
                    // Else run there at a sprint and wait for the ball.
                    if (!isSet) {
                        pace = kPaceSprint;
                        mUnk3C = pace;
                        mCatchMode = kCatchModeWait;
                        SetStart(&start, player, target, standing, &point, 0, 0);
                        mAnimation = PickAnimation(mCatchMode, player, &start);
                        Plan(player, target, &start);
                        PlanRun(player, target);
                        mMovement->mHasDirection = 0;
                        mMovement->SetSetOffTime(-1.0f);
                        mMovement->SetUnk78(player->mFloat724);
                        if (mFlag22) {
                            speed = mMovement->CalculateMovementSpeed(player, target, kPaceSprint,
                                                                      &length);
                            if (speed > player->mFloat72C) {
                                mFlag22 = 0;
                                Plan(player, target, &start);
                                PlanRun(player, target);
                            }
                        }
                    }
                }
            }
        }
    }
    if (mHasBasePlay && mBasePlay.mUnk20 == 7)
        mMovement->SetUnk78(player->mFloat724);
}

// Notes how near the catch is, from the square of the distance to it: an outfielder's is near
// within 23 feet, an infielder's always.
void cCatchGoal::CheckNear(cPlayer* player, float distanceSquared)
{
    float most = 276.0f * 276.0f;
    mIsNear = 0;
    mJogs = 0;
    mUnk94 = 5;
    if (!HasFlag17()) {
        if (player->IsOutfieldSlot()) {
            mUnk94 = 5;
            mIsNear = distanceSquared < most;
            mJogs = 0;
        } else {
            mUnk94 = 0;
            mIsNear = 1;
            mJogs = player->mScene->mBall && player->mScene->mBall->mAction == BALL_HIT
                && distanceSquared < most;
        }
    }
}

// Gives the animations a plan starts from: one for a catch made standing, one for a catch on the run.
void cCatchGoal::GetStartKinds(unsigned int* standing, unsigned int* running)
{
    *standing = 0xEA68D008;
    *running = 0;
    if (mJogs)
        *running = mMovement->GetAnimationForMode(8, 0);
    else
        *running = mMovement->GetAnimationForMode(16, 0);
}

// Looks at the angle of a fly ball. One that comes down steeply above the waist, with time to wait,
// has the player drift under it; a flatter one below that is a low catch.
void cCatchGoal::ChooseHighCatch(cPlayer* player)
{
    float steep = 30.0f * (3.141593f / 180.0f);
    float wait = 1.5f;
    if (mFlag23 && mHasDirection) {
        float angle = asinf(GetDirection().y / Length(GetDirection()));
        if (GetCatchPoint().y > 48.0f) {
            if (angle > steep && mTimeLeft > wait) {
                mFlag22 = 1;
                cTPScene* scene = player->mScene;
                mDriftX = RollDrift(scene);
                if (Abs(mDriftX) > 0.0f)
                    mDriftZ = 0.0f;
                else
                    mDriftZ = RollDrift(scene);
                mFlag9 = 1;
            }
        } else {
            float low = 15.0f * (3.141593f / 180.0f);
            if (angle > low)
                mFlag21 = 1;
        }
    }
}

// Whether event 10 of the ball's flight comes before the catch. Only looks for a catch at the wall.
int cCatchGoal::HasBallEventBeforeCatch(cPlayer* player)
{
    int isBefore = 0;
    if (IsAtWall() || LeapsAtWall()) {
        cBallActor* ball = (cBallActor*)GetWatchedObject(player);
        if (ball) {
            float now = ball->mFlightTime;
            float left = ball->FindNextEventTime(now, 10) - now;
            isBefore = left < mTimeLeft;
        }
    }
    return isBefore;
}

// Whether the player would have to move faster than they can to make a catch this far away in time.
int cCatchGoal::IsTooSlow(cPlayer* player, float speed, float distance, cChooseTarget* target,
                          COORD3 from, COORD3 to, float heading, int moving,
                          int running)
{
    if (distance > 36.0f) {
        float jog = player->GetRunRate(kPaceJog);
        float run = player->GetRunRate(kPaceRun);
        float fast = player->GetRunRate(kPaceRun);
        float most = fast + 39.37008f;
        if (running)
            most = run;
        if (moving) {
            float way = Heading(Subtract(to, from));
            float turn = Abs(AngleBetween(heading, way));
            if (turn > 1.5707964f)
                most = run;
            if (turn > 0.7853982f && running)
                most = (run + jog) * 0.5f;
        }
        return speed > most;
    } else {
        if (mTimeLeft <= 0.0f)
            return 0;
        unsigned int key = GetEventKey(mEvent);
        float time = mTimeCache->GetTime(key);
        float run = distance / player->GetRunRate(kPaceSprint);
        time += run;
        if (target)
            time += target->mPlanTime;
        float part = time / mTimeLeft;
        float slack = 0.25f;
        if (mHasBasePlay && mBasePlay.mUnk20 == 7)
            slack = 0.6f;
        return part > 1.0f + slack;
    }
}

// Whether the player would get to a catch this far away too early at their slowest run.
int cCatchGoal::IsTooFast(cPlayer* player, float speed, float distance, cChooseTarget* target,
                          int running)
{
    if (distance > 36.0f) {
        float jog = player->GetRunRate(kPaceJog);
        float walk = player->GetRunRate(kPaceWalk);
        float run = player->GetRunRate(kPaceRun);
        float least = jog;
        if (distance < 60.0f) {
            float part = (distance - 36.0f) / 24.0f;
            least = walk + part * (jog - walk);
        }
        if (mFlag17)
            least = walk;
        else if (mFlag14)
            least = run;
        if (GetUnk38() == kPaceAllOut) {
            float rate = player->GetRunRate(kPaceRun) - 39.37008f;
            if (running)
                rate = player->GetRunRate(kPaceJog);
            least = rate;
        }
        return speed < least;
    } else {
        if (mTimeLeft <= 0.0f)
            return 1;
        unsigned int key = GetEventKey(mEvent);
        float time = mTimeCache->GetTime(key);
        float run = distance / player->GetRunRate(kPaceJog);
        time += run;
        if (target)
            time += target->mPlanTime;
        float part = time / mTimeLeft;
        float slack = 0.25f;
        if (mHasBasePlay && mBasePlay.mUnk20 == 7)
            slack = 0.6f;
        return part < 1.0f - slack;
    }
}

// Sets where a plan starts from: the target's end or the player as they are now, with any part of
// it replaced.
void cCatchGoal::SetStart(cChooseTarget* start, cPlayer* player, cChooseTarget* target,
                          unsigned int kind, const COORD3* position, const float* heading,
                          const float* speed)
{
    if (target)
        start->Set(target);
    else
        start->Set(player);
    if (position)
        start->PlaceAt(*position);
    if (heading)
        start->Face(*heading);
    if (speed)
        start->SetSpeed(*speed);
    start->mTime = 0.0f;
    start->mFlags |= cAnimationState::kHasTime;
    if (kind)
        start->SetKind(kind);
}

// Moves the catch to where the ball's path meets the glove. Returns whether it moved.
int cCatchGoal::MeetBall(cPlayer* player, cChooseTarget* target)
{
    cTPScene* scene = player->mScene;
    int moved = 0;
    float now = scene->GetFrameTime();
    cBallActor* ball = scene->mBall;
    const float window = 1.0f / 12.0f;
    mTimeOffset = 0.0f;
    mOffset = gZeroCoord3;
    if (mHasDestination && !target && ball->mAction == BALL_HIT && !mFlag22) {
        float catchTime = GetCombinedTime();
        COORD3 point = GetCatchPoint();
        float left = catchTime - now;
        unsigned int key = GetEventKey(mEvent);
        COORD3 hand = mTimeCache->GetPosition(key);
        if (mCatchMode == kCatchModeRun) {
            if (!(mAnimation >= kCatchWallLeft && mAnimation <= kCatchWallLow)) {
                const float reach = 18.0f;
                if (point.y > hand.y + reach) {
                    float time = left;
                    COORD3 meeting = point;
                    while (time <= left + window) {
                        time += 1.0f / 60.0f;
                        meeting = ball->GetPositionAfter(time);
                        if (meeting.y <= hand.y + reach)
                            break;
                    }
                    if (meeting.y < point.y) {
                        moved = 1;
                        mTimeOffset = now + time - catchTime;
                        mOffset = Subtract(meeting, point);
                    }
                }
            }
        } else if (mCatchMode == kCatchModeStand || mCatchMode == kCatchModeWait) {
            if (mAnimation >= kCatchStanding && mAnimation <= kCatchStandingFast) {
                if (IsAnimationCode3_4_7Or16(player, 0) || IsAnimationCode5(player, 0)) {
                    COORD3 position = gZeroCoord3;
                    float heading = 0.0f;
                    GetStart(player, 0, &position, &heading, 0, 0, 0, 0);
                    COORD3 glove;
                    EAGL::Transform placement;
                    COORD3 scale = player->mScale;
                    placement.BuildSRT(scale.x, scale.y, scale.z, 0.0f, heading * 57.295773f,
                                       0.0f, position.x, position.y, position.z);
                    placement.TransformPoint(hand, glove);
                    COORD3 meeting;
                    float time =
                        ball->FindNearestTime(glove, left - window, left + window, &meeting, 0);
                    if (time > left - window && time < left + window) {
                        moved = 1;
                        mTimeOffset = now + time - catchTime;
                        mOffset = Subtract(meeting, point);
                    }
                }
            }
        }
    }
    return moved;
}

// Plans the player's move to the catch: to where they have to stand for the animation to put the
// glove on the ball, facing the way the catch needs, in time to start it. Returns whether the spot
// is far enough off for the animation to have room.
bool cCatchGoal::PlanRun(cPlayer* player, cChooseTarget* target)
{
    bool hasRoom = true;
    mMovement->ClearResult();
    COORD3 spot;
    COORD3 way;
    COORD3 point = gNoCoords;
    if (mHasDestination)
        point = GetCatchPointOnGround();
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
    if (!mHasDestination) {
        mMovement->ClearResult();
        mMovement->mMode = kModeNone;
        return true;
    }
    cBallActor* ball = player->mScene->mBall;
    float facing = 0.0f;
    if (mAnimation >= kCatchWallLowBall && mAnimation <= kCatchWallLow) {
        // At the wall they face half way between the ball's point and the wall, and up the wall the
        // ball's path is bent to where the animation has the glove.
        COORD3 away = Subtract(position, point);
        way = Negate(Add(Normalize(away), Normalize(GetWallNormal())));
        facing = Heading(way);
        if (ball) {
            // How far in front of the wall each animation has the glove, in inches.
            float forward = 0.0f;
            float forward17 = 0.0f;
            float forward18 = -2.0f;
            float forward19 = 6.0f;
            float forward20 = 6.0f;
            float forward21 = 4.0f;
            float forward22 = 0.0f;
            float forward23 = -18.0f;
            bool bends = true;
            switch (mAnimation) {
            case kCatchWallLeft:
                forward = forward17;
                break;
            case kCatchWallRight:
                forward = forward18;
                break;
            case kCatchWallHighLeft:
                forward = forward19;
                break;
            case kCatchWallHighRight:
                forward = forward20;
                break;
            case kCatchWallFastLeft:
                forward = forward21;
                break;
            case kCatchWallFastRight:
                forward = forward22;
                break;
            case kCatchWallLow:
                forward = forward23;
                break;
            default:
                bends = false;
                break;
            }
            if (bends) {
                COORD3 meeting = Subtract(mWallPoint, Scale(way, forward));
                meeting.y = GetCatchPoint().y;
                if (!mFlag12) {
                    float left = GetCombinedTime() - player->mScene->GetFrameTime();
                    ball->BendToCatch(meeting, 0, 0.0f, left, -1.0f);
                }
                point.x = meeting.x;
                point.z = meeting.z;
            }
        }
    } else {
        way = Subtract(point, position);
        if (mCatchMode != kCatchModeRun && mCatchMode != kCatchModeRunIn && mHasDirection)
            facing = Heading(mDirection);
        else
            facing = Heading(way);
    }
    if (mAnimation == kCatchAtBase) {
        unsigned int handsKey = GetEventKey(5);
        unsigned int key = GetEventKey(mEvent);
        COORD3 reach = mTimeCache->GetPosition(handsKey);
        reach.y = 0.0f;
        float time = mTimeCache->GetTime(key);
        COORD3 base = GetCatchTargetPoint();
        cSceneObject placement;
        COORD4 local = {reach.x, 0.0f, reach.z, 0.0f};
        COORD4 turned;
        placement.SetAngles(0.0f, facing, 0.0f);
        placement.TransformLocalPoint(&local, &turned);
        spot = Subtract(base, DropW(turned));
        way = HeadingDirection(facing);
        mMovement->SetDestination(spot);
        mMovement->SetDirection(way);
        float start;
        float at = GetCombinedTime();
        if (at > 0.0f) {
            start = at - time;
            mMovement->SetUnk74(start);
        }
        hasRoom = true;
    } else if (!mHasDestination) {
        // Never reached: without a destination the plan is over at the top.
        unsigned int key = GetEventKey(mEvent);
        float time = mTimeCache->GetTime(key);
        COORD3 base = mBasePlay.mBasePoint;
        spot = base;
        way = HeadingDirection(facing);
        mMovement->SetDestination(spot);
        mMovement->SetDirection(way);
        float start;
        float at = GetCombinedTime();
        if (at > 0.0f) {
            start = at - time;
            mMovement->SetUnk74(start);
        }
        hasRoom = true;
    } else {
        unsigned int key = GetEventKey(mEvent);
        COORD3 reach = mTimeCache->GetPosition(key);
        reach.y = 0.0f;
        float length = FlatLength(reach);
        float time = mTimeCache->GetTime(key);
        if (mCatchMode == kCatchModeRun) {
            reach.x = 0.0f;
            reach.y = 0.0f;
            reach.z = length;
        }
        // A run needs room for its start as well as for the catch.
        float extra = 0.0f;
        if (mCatchMode == kCatchModeRun || mCatchMode == kCatchModeRunIn) {
            if (IsAnimationCode3_4_7Or16(player, target) || IsAnimationCode5(player, target))
                extra = 48.0f;
            if (mCatchMode == kCatchModeRunIn) {
                const float step = 36.0f;
                extra += step;
            }
        }
        float distance = FlatLength(Subtract(position, point));
        float part = distance / (length + extra);
        float least = 0.95f;
        if (mHasBasePlay && mBasePlay.mUnk20 == 7)
            least = 0.6f;
        else if (mUnk94 == 0)
            least = 0.8f;
        // Closer than the animation moves: its reach is made shorter, down to a point.
        if (part < least)
            hasRoom = false;
        part = CLAMP(part, least, 1.0f);
        ScaleBy(reach, part);
        cSceneObject placement;
        COORD4 local = {reach.x, 0.0f, reach.z, 0.0f};
        COORD4 turned;
        placement.SetAngles(0.0f, facing, 0.0f);
        placement.TransformLocalPoint(&local, &turned);
        spot = Subtract(point, DropW(turned));
        mMovement->SetDestination(spot);
        mMovement->SetDirection(way);
        if (mHasDirection)
            mMovement->SetUnk8C(GetDirection());
        float start;
        float at = GetCombinedTime();
        if (at > 0.0f) {
            start = at - time;
            mMovement->SetUnk74(start);
        }
    }
    if (mCatchMode != kCatchModeStand) {
        if (mJogs) {
            mMovement->mExtraModes = kModeJog;
            mMovement->mBarredModes = kModeStand | kModeTurn | kModeStep | kModeRun;
            if (mFlag22)
                PassFlag12(0);
            else
                PassFlag12(1);
        } else {
            mMovement->mExtraModes = kModeRun;
            mMovement->mBarredModes = kModeStand | kModeTurn | kModeStep | kModeJog;
        }
    }
    if (ball && ball->mAction == BALL_HIT && mCatchMode == kCatchModeStand
        && (mAnimation == kCatchStanding || mAnimation == kCatchStandingFast)) {
        if (IsAnimationCode3_4_7Or16(player, 0) || IsAnimationCode5(player, 0)) {
            unsigned int key = GetEventKey(mEvent);
            float time = mTimeCache->GetTime(key);
            if (mTimeLeft < time + gCatchStayTime) {
                if (FlatDistanceSquared(mMovement->GetDestination(), position)
                    < gCatchStayDistanceSquared)
                    mMovement->SetDestination(position);
            }
        }
    }
    return hasRoom;
}

// The kind of catch for the way the player makes it, from where the plan starts. At a wall the
// height of the ball and the time left pick one of the catches made on the wall itself.
int cCatchGoal::PickAnimation(int mode, cPlayer* player, cChooseTarget* target)
{
    if (mode == kCatchModeUnset)
        mode = kCatchModeStand;
    int pace = GetUnk38();
    // Not used: each catch at the wall asks for the place again.
    COORD3 start;
    GetStart(player, target, &start, 0, 0, 0, 0, 0);
    int animation = kCatchUnset;
    if (mode == kCatchModeStand && mFlag18)
        return kCatch12;
    if (mode == kCatchModeRun && mLeapsAtWall) {
        COORD3 position = gZeroCoord3;
        GetStart(player, target, &position, 0, 0, 0, 0, 0);
        COORD3 way = Subtract(GetCatchPoint(), position);
        float turn = AngleBetween(Heading(GetDirection()), Heading(way));
        bool fromLeft = turn > 0.0f;
        float speed = FlatLength(Subtract(position, GetCatchPoint())) / mTimeLeft;
        bool isFast = speed > gWallLeapFastSpeed;
        if (GetCatchPoint().y > 111.0f) {
            if (fromLeft)
                return kCatchWallHighLeft;
            return kCatchWallHighRight;
        } else if (GetCatchPoint().y < 66.0f) {
            return kCatchWallLow;
        } else if (isFast) {
            if (fromLeft)
                return kCatchWallFastLeft;
            return kCatchWallFastRight;
        } else {
            if (fromLeft)
                return kCatchWallLeft;
            return kCatchWallRight;
        }
    }
    if (mAtWall && mode == kCatchModeRun) {
        COORD3 position = gZeroCoord3;
        GetStart(player, target, &position, 0, 0, 0, 0, 0);
        bool fromLeft = false;
        COORD3 way = Subtract(GetCatchPoint(), position);
        if (mHasDirection) {
            float turn = AngleBetween(Heading(GetDirection()), Heading(way));
            fromLeft = turn > 0.0f;
        }
        // The animations are turned round for a left-hander.
        if (player->SceneSlot4())
            fromLeft = !fromLeft;
        float near = 20.0f;
        if (GetCatchPoint().y < 24.0f)
            near = 4.0f;
        COORD3 fromWall = Subtract(position, mWallPoint);
        if (fromWall.x * fromWall.x + fromWall.z * fromWall.z > (near * 12.0f) * (near * 12.0f)) {
            if (GetCatchPoint().y < 24.0f) {
                return kCatchWallLowBall;
            } else if (GetCatchPoint().y > 90.0f && mFlag23) {
                float offWall = FlatLengthSquared(Subtract(mWallPoint, GetCatchPoint()));
                if (offWall < 36.0f * 36.0f) {
                    float speed = FlatLength(Subtract(position, GetCatchPoint())) / mTimeLeft;
                    bool isFast = speed > gWallFastSpeed;
                    if (GetCatchPoint().y > 111.0f) {
                        if (fromLeft)
                            return kCatchWallHighLeft;
                        return kCatchWallHighRight;
                    } else if (isFast) {
                        if (fromLeft)
                            return kCatchWallFastLeft;
                        return kCatchWallFastRight;
                    } else {
                        if (fromLeft)
                            return kCatchWallLeft;
                        return kCatchWallRight;
                    }
                }
            } else if (GetCatchPoint().y > 48.0f) {
                float offWall = FlatLengthSquared(Subtract(mWallPoint, GetCatchPoint()));
                if (offWall < 168.0f * 168.0f)
                    return kCatchWallBehind;
            }
        }
    }
    switch (pace) {
    case kPaceWalk:
    case kPaceJog:
    case kPaceRun:
    case kPaceSprint:
        animation = kCatchStanding;
        if (mode == kCatchModeRun)
            animation = kCatchRunning;
        break;
    case kPaceAllOut:
        animation = kCatchStandingFast;
        if (mode == kCatchModeRun)
            animation = kCatchRunningFast;
        break;
    // There is no such pace.
    case 5:
        break;
    }
    return animation;
}

// Uses the explicit target point if supplied, otherwise a point from the fielding table.
COORD3 cCatchGoal::GetCatchTargetPoint()
{
    if (mUseTargetPoint)
        return mTargetPoint;
    return kBasePositions[mUnkA0];
}

// Turns a player who waits for the ball towards the facing asked for, when they are more than 10
// degrees off it.
int cCatchGoal::CheckFacing(cPlayer* player)
{
    if (mHasDirection) {
        float heading = player->mNodes618[0]->GetHeading();
        float wanted = atan2f(mDirection.x, mDirection.z);
        if (Abs(AngleBetween(heading, wanted)) > 0.17453295f)
            player->Unk80244858(wanted);
        else
            mUnkCC = 1000.0f;
    }
    return 1;
}

// Whether the player bobbles the ball: a hit ball faster than 25 miles an hour, when they were told
// to, or any the debug switches say.
int cCatchGoal::IsBobbled()
{
    cBallActor* ball = GetMovementRequestOwner(this)->mScene->mBall;
    if ((ball && ball->mAction == BALL_HIT && gBobbleHitBallActive) || gAlwaysBobbleActive)
        return 1;
    if (!gNeverBobbleActive && ball && ball->mAction == BALL_HIT && mFlag16 && mBallSpeed > 440.0f)
        return 1;
    return 0;
}

// Whether the player drops the ball: a hit ball faster than 25 miles an hour, when they were told to,
// or any the debug switches say. In play mode 1 only one caught below two feet is dropped.
int cCatchGoal::IsDropped()
{
    cBallActor* ball = GetMovementRequestOwner(this)->mScene->mBall;
    if ((ball && ball->mAction == BALL_HIT && gDropHitBallActive) || gAlwaysDropActive)
        return 1;
    if (!gNeverDropActive && ball && ball->mAction == BALL_HIT && mFlag15 && mBallSpeed > 440.0f
        && (mCatchMode != kCatchModeRun || (mHasDestination && GetCatchPoint().y < 24.0f)))
        return 1;
    return 0;
}

// Checks the option set by the fielding catch setup.
bool cCatchGoal::HasFlag12()
{
    return mFlag12 != 0;
}

// Whether the ball comes to the player between a foot and four feet high, with no step to take.
int cCatchGoal::IsAtChest()
{
    if (mCatchMode == kCatchModeRun && mUnk94 == 10 && mHasDestination) {
        if (GetCatchPoint().y > 12.0f && GetCatchPoint().y < 48.0f)
            return 1;
    }
    return 0;
}

// Whether a player waiting under a fly ball has less than 0.7 seconds left to wait.
int cCatchGoal::IsWaitOver()
{
    if (mFlag22) {
        float now = GetMovementRequestOwner(this)->mScene->GetFrameTime();
        float soon = 0.7f;
        if (mStartTime - now < soon)
            return 1;
    }
    return 0;
}

// Seconds the catch takes to reach the ball at the rate it plays, or -1 when that is not known.
float cCatchGoal::GetPlayTime()
{
    float time = -1.0f;
    if (mTimeToCatch > 0.0f) {
        float rate = GetMovementRequestOwner(this)->mRecord734.Get(kValue09);
        if (rate > 0.0f)
            time = mTimeToCatch / rate;
    }
    return time;
}

// How many seconds the player has to spare before they must leave for the catch, or start it when
// there is no run to make; 999 when the start is not known.
float cCatchGoal::GetTimeToSpare()
{
    if (mStartTime == 0.0f)
        return 999.0f;
    float now = GetMovementRequestOwner(this)->mScene->GetFrameTime();
    float spare = 0.0f;
    if (mMovement->mHasDestination && mCatchMode == kCatchModeRun) {
        float distance = FlatLength(Subtract(mMovement->GetDestination(),
                                             GetMovementRequestOwner(this)->GetGroundPosition()));
        distance -= 12.0f;
        if (distance > 0.0f) {
            float speed = mMovement->LimitSpeed(GetMovementRequestOwner(this), -1.0f, 0);
            if (speed > 0.0f)
                spare = distance / speed;
            float early = 0.2f;
            spare -= early;
        }
    } else {
        spare = mStartTime - now;
    }
    return spare;
}

// Whether another request asks for the catch this goal is already making, within a foot and 0.35
// seconds. This goal then takes over the other's time.
bool cCatchGoal::HasSameGoal(const cCatchGoal* other)
{
    if (!other)
        return 0;
    if (mUseAnimation && other->mUseAnimation)
        return mAnimation == other->GetAnimation();
    if (mHasDestination && other->mHasDestination && mFlag12 == other->mFlag12
        && HasFlag13() == other->HasFlag13() && mUnk9C == other->GetUnk9C()) {
        COORD3 point = GetDestination();
        COORD3 otherPoint = other->GetCatchPoint();
        COORD3 offset = Subtract(point, otherPoint);
        if (DotProduct(offset, offset) < 144.0f
            && Abs(mTime - other->GetCombinedTime()) <= 0.35f) {
            if (mMovement->mUseUnk74) {
                float change = mTime - other->GetCombinedTime();
                mMovement->SetUnk74(mMovement->GetUnk74() - change);
            }
            mTime = other->GetCombinedTime();
            return 1;
        }
    }
    return 0;
}

// Copies in the play at a base, and sets the request up for its kind.
void cCatchGoal::SetBasePlay(const cBasePlaySetup& setup)
{
    mBasePlay = setup;
    mHasBasePlay = 1;
    if (setup.mUnk24 & 0x20)
        mHasBasePlay = 0;
    if (mHasBasePlay && mBasePlay.mUnk2C == 3
        && !(mBasePlay.mUnk28 >= 4 && mBasePlay.mUnk28 <= 6))
        mFlag12 = 1;
    mUnk9C = -1;
    switch (setup.mUnk20) {
    case 0:
        break;
    case 2:
        mUnk9C = 1;
        mTargetPoint = setup.mBasePoint;
        mUseTargetPoint = 1;
        break;
    case 3:
        mUnk9C = 0;
        mTargetPoint = setup.mBasePoint;
        mUseTargetPoint = 1;
        break;
    case 1:
    case 4:
    case 5:
        mFlag14 = 1;
        break;
    case 6:
        mFlag13 = 1;
        break;
    case 7:
        if (!mHasDestination)
            SetDestination(setup.mUnk10);
        mFlag17 = 1;
        break;
    case 8:
        mFlag18 = 1;
        break;
    }
    SetFacing(HeadingDirection(setup.mHeading), gZeroCoord3);
}

// Works out the catch of a play at a base before it is made: how many seconds it takes, where the
// glove meets the throw, and for play 7 where the fielder stands. Returns 0 when the goal has
// no play at a base.
int cCatchGoal::GetCatchAtBase(float* time, COORD3* glove, int quick, COORD3* stand, int unused)
{
    if (!mHasBasePlay)
        return 0;
    int found = 0;
    *time = 0.0f;
    cPlayer* player = GetMovementRequestOwner(this);
    COORD3 position = player->mPosition;
    cAnimationNode* node = GetMovementRequestOwner(this)->mNodes618[0];
    unsigned int kind = node->mKindId;
    if (kind == GetPlayCatchState(mBasePlay.mUnk20)) {
        cAnimationState state;
        state.mFlags = 0;
        unsigned int key = GetEventKey(mEvent);
        if (mBasePlay.mUnk20 == 7) {
            float left = 0.0f;
            node->PlayAhead(&state, kind, key, &left, 0, 0, 0, 0x10);
            found = 1;
            *time = left;
            float way = HeadingTo(position, mBasePlay.mUnk10);
            float turn = AngleBetween(mBasePlay.mHeading, way);
            COORD3 reach = GetCatchSpot(player, mBasePlay.mUnk20, mBasePlay.mUnk24,
                                        mBasePlay.mUnk28, mBasePlay.mUnk2C, &turn, 0).mPoint;
            *glove = mBasePlay.mUnk10;
            glove->y = reach.y;
        } else {
            float left;
            COORD3 points[2];
            int nodes[2];
            nodes[0] = gHipsNode;
            nodes[1] = lbl_8061EC9C[0];
            left = 0.0f;
            node->PlayAhead(&state, kind, key, &left, 2, nodes, points, 0, 0, 0x10);
            if (nodes[1] != lbl_8061EC9C[0]) {
                found = 1;
                *glove = points[1];
                *time = left;
            }
        }
    }
    if (!found) {
        if (mBasePlay.mUnk20 == 7) {
            float way = HeadingTo(position, mBasePlay.mUnk10);
            COORD3 direction = HeadingDirection(way);
            float turn = AngleBetween(mBasePlay.mHeading, way);
            cCatchSpot spot = GetCatchSpot(player, mBasePlay.mUnk20, mBasePlay.mUnk24,
                                           mBasePlay.mUnk28, mBasePlay.mUnk2C, &turn, 0);
            COORD3 reach = spot.mPoint;
            *time = spot.mTime;
            if (glove) {
                *glove = mBasePlay.mUnk10;
                glove->y = reach.y;
            }
            float distance = Sqrt(FlatDistanceSquared(position, mBasePlay.mUnk10));
            float length = FlatLength(reach);
            float part = distance / length;
            part = CLAMP(part, 0.0f, 1.0f);
            COORD3 feet = Subtract(mBasePlay.mUnk10, Scale(direction, length * part));
            feet.y = 0.0f;
            if (stand)
                *stand = feet;
            *time += GetTimeToReach(player, 0, feet, 7, quick, unused);
        } else {
            if (glove) {
                COORD3 up = gUnitY;
                COORD3 forward = HeadingDirection(mBasePlay.mHeading);
                COORD3 side = Normalize(CrossProduct(up, forward));
                cCatchSpot spot = GetCatchSpot(player, mBasePlay.mUnk20, mBasePlay.mUnk24,
                                               mBasePlay.mUnk28, mBasePlay.mUnk2C, 0, 0);
                COORD3 reach = spot.mPoint;
                *time = spot.mTime;
                *glove = Add(Add(mBasePlay.mBasePoint, Scale(forward, reach.z)),
                             Scale(side, reach.x));
                glove->y = reach.y;
            }
            *time += GetTimeToReach(player, 0, mBasePlay.mBasePoint, mBasePlay.mUnk20, quick,
                                    unused);
        }
    }
    return 1;
}

// How many seconds the player needs to get to a point and into the stance for a play at a base: the
// start of the run, the turn, the run itself and, for the plays that end with one, a last step of 0.4
// seconds.
float cCatchGoal::GetTimeToReach(cPlayer* player, cChooseTarget* target, COORD3 point, int play,
                                 int quick, int)
{
    float time = 0.0f;
    float speed = player->GetRunRate(mUnk38);
    int hasLastStep;
    switch (play) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 8:
        hasLastStep = 1;
        break;
    default:
        hasLastStep = 0;
        break;
    }
    COORD3 position = gZeroCoord3;
    float heading = 0.0f;
    float startSpeed = 0.0f;
    unsigned int kind;
    GetStart(player, target, &position, &heading, &startSpeed, 0, &kind, 0);
    float distance = Sqrt(FlatDistanceSquared(position, point));
    float way = Heading(Subtract(point, position));
    float turn = AngleBetween(way, heading);
    cAnimationState state;
    state.mFlags = 0;
    float settleTime = 0.0f;
    player->mNodes618[0]->PlayAhead(&state, 0xA32A6AB4, lbl_806242B0, &settleTime, 0, 0, 0, 0);
    state.mFlags = 0;
    float startTime = 0.0f;
    player->mNodes618[0]->PlayAhead(&state, 0x2D9F492A, lbl_806242B0, &startTime, 0, 0, 0, 0);
    const float near = 12.0f;
    int isSettled = settleTime < 0.05f;
    int isStarted = startTime < 0.05f;
    if (distance > near || (!isStarted && !isSettled)) {
        float turnPart = 0.0f;
        float stepPart = 0.0f;
        float settlePart = 0.0f;
        int settles = 0;
        int turns = 0;
        int steps = 0;
        float left = 1.0f - player->mNodes618[0]->GetAnimationTime(0);
        float part = 1.0f;
        switch (kind) {
        case 0x97F6F9F4:
        case 0xC96D745B:
        case 0xF469A7C1:
            // Falls through, and the next line replaces the value at once.
            settlePart = left;
        case 0x7133B4CB:
        case 0xDB410FF7:
            settlePart = left * 1.5f;
            settles = 1;
            // Falls through: the turn comes after the settling.
        case 0xA713FF5B:
        case 0x3453C76B:
        case 0x44D39191:
        case 0xCA0C5FC1:
            part = left;
            if (!settles)
                turns = 1;
            // Falls through: how long the turn takes depends on its angle.
        case 0x7942CA79:
        case 0xB4F5C907:
        case 0xEA68D008:
        case 0xEFF17291: {
            float share = Abs(turn) * 0.4774648f;
            share = CLAMP(share, 0.5f, 1.0f);
            turnPart = part * share;
            break;
        }
        case 0x998C3D11:
            steps = 1;
            stepPart = left;
            break;
        default: {
            float angle = 0.0f;
            int shortStep = 0;
            if (ShouldFinishTurn(player, target, point, point, 0, &angle, &shortStep,
                                 3.141593f / 4.0f, 0)) {
                float share = Abs(angle) * 0.4774648f;
                share = CLAMP(share, 0.5f, 1.0f);
                stepPart = left * share;
            }
            break;
        }
        }
        if (quick && hasLastStep && settles)
            return settleTime;
        float extra = 0.0f;
        if (IsAnimationCode28Or29(player, target) == 1)
            extra = lbl_8061E6E4;
        else if (IsAnimationCode22Or25Alternate(player, target) == 1
                 || IsAnimationCode20(player, target) == 1)
            extra = lbl_8061E6E8;
        if (extra != 0.0f) {
            time += left * extra;
            part = 1.0f;
            float share = Abs(turn) * 0.4774648f;
            share = CLAMP(share, 0.5f, 1.0f);
            turnPart = part * share;
        }
        if (settles && hasLastStep == 1) {
            float off = Abs(AngleBetween(heading, way));
            if (off < 0.7853982f) {
                distance -= left * 70.8f;
                distance = MAX(distance, 0.0f);
            }
        }
        if (distance > 48.0f) {
            distance -= turnPart * 48.0f;
        } else {
            float share = distance / 48.0f;
            distance = 0.0f;
            turnPart *= share;
        }
        distance = MAX(distance, 0.0f);
        float settleLeft = 0.0f;
        if (settles && settleTime > 0.0f)
            settleLeft = settleTime;
        else
            settleLeft = settlePart * lbl_8061E6EC;
        float turnLeft = 0.0f;
        if (turns && startTime > 0.0f)
            turnLeft = startTime;
        else
            turnLeft = turnPart * lbl_8061E6F0;
        float stepLeft = 0.0f;
        if (steps && startTime > 0.0f)
            stepLeft = startTime;
        else
            stepLeft = stepPart * lbl_8061E6F4;
        time += settleLeft;
        time += turnLeft;
        time += stepLeft;
        if (turnPart > 0.0f || stepPart > 0.0f) {
            float length = lbl_8061E6FC;
            length = CLAMP(length, 0.0f, distance);
            float rate = lbl_8061E6F8;
            rate = CLAMP(rate, 0.0f, speed);
            time += length / rate;
            distance -= lbl_8061E6FC;
            distance = MAX(distance, 0.0f);
        }
        if (hasLastStep) {
            // The short way is meant to take a part of 0.4 seconds, but the distance is cleared
            // first.
            if (distance < 70.8f) {
                distance = 0.0f;
                time += distance / 70.8f * 0.4f;
            } else {
                distance -= 70.8f;
                time += 0.4f;
            }
        }
        time += distance / speed;
    }
    return time;
}

// Where the player catches the ball.
COORD3 cCatchGoal::GetCatchPoint() const
{
    COORD3 point = Add(GetDestination(), mOffset);
    return point;
}

// The spot on the ground below the catch.
COORD3 cCatchGoal::GetCatchPointOnGround()
{
    COORD3 point = Add(GetDestination(), mOffset);
    point.y = 0.0f;
    return point;
}

// Combines the fielding time with the catch goal's timing offset.
float cCatchGoal::GetCombinedTime() const
{
    return mTime + mTimeOffset;
}

// Reads the glove positions of every group of catches that has not been read yet.
void cCatchGoal::LoadCatchPoints(cPlayer* player)
{
    for (int i = 0; i < kCatchPointGroups; i++) {
        if (!gCatchPoints[i].mLoaded) {
            cState* state = cState::Find(GetCatchState(i));
            cTunables* chooser =
                (cTunables*)cTunablesList::Get()->FindValue(state->GetChooserListName());
            if (chooser->GetTypeId() == 0x42D34230) {
                int count = ((cMatrixChooser*)chooser)->FindCatchPoints(player,
                                                                        gCatchPoints[i].mPoints);
                gCatchPoints[i].mCount = CLAMP(count, 0, 255);
                gCatchPoints[i].mLoaded = 1;
            }
        }
    }
}

// Moves the entries of a state's list of catches to where their animations catch the ball, for the
// lists that ask for it.
void cCatchGoal::RepositionCatches(cPlayer* player, unsigned int name)
{
    cState* state = cState::Find(name);
    if (state) {
        cTunables* chooser =
            (cTunables*)cTunablesList::Get()->FindValue(state->GetChooserListName());
        if (chooser && chooser->GetTypeId() == 0x42D34230)
            ((cMatrixChooser*)chooser)->FindCatchPoints(player, 0);
    }
}

// The state whose catches make up a group.
unsigned int cCatchGoal::GetCatchState(int group)
{
    unsigned int state = 0;
    switch (group) {
    case 1:
        state = 0x4EEBDCEC;
        break;
    case 2:
        state = 0x193EE819;
        break;
    case 3:
        state = 0xCA50EF74;
        break;
    case 4:
        state = 0x9FE2E6D1;
        break;
    case 0:
        state = 0x6BCA31A3;
        break;
    case 5:
        state = 0x5B23BCCF;
        break;
    }
    return state;
}

// The state whose catches serve a kind of play at a base.
unsigned int cCatchGoal::GetPlayCatchState(int play)
{
    return GetCatchState(GetCatchGroup(play));
}

// The group of catches for a kind of play at a base.
int cCatchGoal::GetCatchGroup(int play)
{
    int group = 1;
    switch (play) {
    case 1:
    case 4:
    case 5:
        group = 1;
        break;
    case 6:
        group = 2;
        break;
    case 3:
        group = 3;
        break;
    case 2:
        group = 4;
        break;
    case 8:
        group = 0;
        break;
    case 7:
        group = 5;
        break;
    }
    return group;
}

// Where on the zone in front of the fielder the throw arrives, for a kind of play at a base.
COORD2 cCatchGoal::GetThrowSpot(int play, unsigned int sides, int spot, int miss)
{
    return GetSpot(GetCatchGroup(play), sides, spot, miss);
}

// The same for a group of catches. A good throw comes to the middle; one that misses comes in at
// one of twelve spots around it, nearer or further out.
COORD2 cCatchGoal::GetSpot(int group, unsigned int sides, int spot, int miss)
{
    COORD2 point;
    point.x = 0.5f;
    point.y = 0.5f;
    float x = 0.0f;
    float y = 0.0f;
    if (spot != -1) {
        if (miss == 1) {
            switch (spot) {
            case 11:
                x = 0.0f;
                y = 0.25f;
                break;
            case 0:
                x = 0.25f;
                y = 0.25f;
                break;
            case 1:
            case 2:
                x = 0.25f;
                y = 0.0f;
                break;
            case 3:
            case 4:
                x = 0.25f;
                y = -0.25f;
                break;
            case 5:
                x = 0.0f;
                y = -0.25f;
                break;
            case 6:
            case 7:
                x = -0.25f;
                y = -0.25f;
                break;
            case 8:
            case 9:
                x = -0.25f;
                y = 0.0f;
                break;
            case 10:
                x = -0.25f;
                y = 0.25f;
                break;
            }
        } else if (miss == 2 || miss == 3) {
            switch (spot) {
            case 11:
                x = 0.0f;
                y = 0.5f;
                break;
            case 0:
                x = 0.5f;
                y = 0.5f;
                break;
            case 1:
                x = 0.5f;
                y = 0.0f;
                break;
            case 2:
                x = 0.5f;
                y = -0.25f;
                break;
            case 3:
                x = 0.5f;
                y = -0.5f;
                break;
            case 4:
                x = 0.25f;
                y = -0.5f;
                break;
            case 5:
                x = 0.0f;
                y = -0.5f;
                break;
            case 6:
                x = -0.25f;
                y = -0.5f;
                break;
            case 7:
                x = -0.5f;
                y = -0.5f;
                break;
            case 8:
                x = -0.5f;
                y = -0.25f;
                break;
            case 9:
                x = -0.5f;
                y = 0.0f;
                break;
            case 10:
                x = -0.5f;
                y = 0.5f;
                break;
            }
            if (miss == 3) {
                x *= 2.0f;
                y *= 2.0f;
            }
        }
        x = -x;
    }
    if (group >= 0 && group <= 4) {
        point.y = sides & 2 ? point.y - 0.25f : point.y;
        point.x = sides & 4 ? point.x - 0.25f : point.x;
        point.x = sides & 8 ? point.x + 0.25f : point.x;
        point.y += y;
        point.x += x;
    } else if (group == 5) {
        point.y = sides & 2 ? point.y - 0.25f : point.y;
        point.y += y;
    }
    return point;
}

// Where the glove catches a throw for a kind of play at a base, from the catch in the list that is
// nearest to where the throw arrives, and how long that catch takes to get there.
cCatchSpot cCatchGoal::GetCatchSpot(cPlayer* player, int play, unsigned int sides, int spot, int miss,
                                    const float* heading, int)
{
    int group = GetCatchGroup(play);
    const cCatchPointList& list = gCatchPoints[group];
    int count = list.mCount;
    COORD2 wanted = GetSpot(group, sides, spot, miss);
    if (play == 7)
    {
        wanted.x = *heading * 0.15915494f + 0.5f;
        wanted.x = CLAMP(wanted.x, 0.0f, 1.0f);
    }
    if (player->SceneSlot4())
        wanted.x = 1.0f - wanted.x;
    int best = -1;
    float x;
    float y;
    float distance;
    float nearest = 10.0f;
    const float part = 1.0f / 255.0f;
    for (int i = 0; i < count; i++) {
        const cCatchPoint& entry = list.mPoints[i];
        x = entry.mListX * part - wanted.x;
        y = entry.mListY * part - wanted.y;
        distance = x * x + y * y;
        if (distance < nearest) {
            nearest = distance;
            best = i;
        }
    }
    cCatchSpot result;
    const float frame = 1.0f / 60.0f;
    const float step = 2.0f;
    result.mTime = gCatchPoints[group].mPoints[best].mTime * frame;
    result.mPoint.x = gCatchPoints[group].mPoints[best].mX * step;
    result.mPoint.y = gCatchPoints[group].mPoints[best].mY * step;
    result.mPoint.z = gCatchPoints[group].mPoints[best].mZ * step;
    if (spot >= 4 && spot <= 6) {
        if (miss >= 2 && miss <= 3)
            result.mPoint.y = -result.mPoint.y;
    } else if (miss == 3) {
        AddTo(result.mPoint, Scale(Scale(Normalize(result.mPoint), 1.0f), 12.0f));
    }
    MirrorPoint(player, &result.mPoint);
    return result;
}

// Turns a point from the animations' right-handed fielder into one for this player: mirrored for a
// left-hander, and to their size.
void cCatchGoal::MirrorPoint(cPlayer* player, COORD3* point)
{
    if (player->SceneSlot4())
        point->x = -point->x;
    float scale = player->mModelScaleFactor;
    ScaleBy(*point, scale);
}
