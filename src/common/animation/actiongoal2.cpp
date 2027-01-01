#include "common/animation/actiongoal2.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

// Clears the common kind and this payload's update state.
void cHideGoal::Reset()
{
    mEvent = 0;
    mWaitsForAnimation = 0;
}

// Hides the player. A goal told to wait first lets the current animation play to its end.
int cHideGoal::Update(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    if (mWaitsForAnimation == 1 && node->GetAnimationTime(0) < 1.0f)
        return 1;
    player->SetModelNoPose(1);
    return 0;
}

// Allows the next update to apply its animation selection.
void cAnimationGoal::Reset()
{
    mStarted = 0;
}

// Plays the animation from its start, once, and is done when the player is in it. In scene mode 3 the
// next action then starts in the same frame.
int cAnimationGoal::Update(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    if (!mStarted) {
        mStarted = 1;
        if (node->mKindId == mAnimation)
            node->StartState(mAnimation, 0.0f, 0);
        else
            node->SetState(mAnimation, false, 0);
    }
    if (node->mKindId != mAnimation)
        return 1;
    return player->mScene->mMode == 3 ? 2 : 0;
}

// Plans the animation from where the plan is to its last event, or as far as time goes.
void cAnimationGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int, float time,
                                   COORD3* points, int* selection, int pointCount)
{
    unsigned int event = gEndEvent;
    float left = 0.0f;
    int flags = 0;
    if (time >= 0.0f) {
        left = time - target->mPlanTime;
        if (left <= 0.0f) {
            target->EndAt(time);
            return;
        }
        flags = 0x20;
    }
    player->mNodes618[0]->PlayAhead(target, mAnimation, event, &left, pointCount, selection,
                                    points, 0, 0, flags | 2);
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
}

// Records the key the action dispatcher uses to compare two requests.
void cAnimationGoal::SetActionKey(unsigned int key)
{
    mAnimation = key;
}

// Checks whether an existing request uses the same action key.
bool cAnimationGoal::HasSameActionKey(const cAnimationGoal& other)
{
    return other.mAnimation == mAnimation;
}

// Starts a kind-2 action without a key or an explicit point.
void cStandGoal::Reset()
{
    mEvent = 0;
    mPose = kPoseUnset;
    mTurning = -1;
    mBase = -1;
    mPoint = gZeroCoord3;
    mHasPoint = 0;
    mTurnStarted = 0;
}

// Sets which pose to stand in.
cStandGoal* cStandGoal::SetPose(int pose)
{
    // Asks for a player who is not a fielder again, and does nothing with them.
    cPlayer* player = GetMovementRequestOwner(this);
    if (player->mSlot > kSlotRightFielder)
        player = GetMovementRequestOwner(this);
    mPose = pose;
    return this;
}

// Sets the base a fielder holds the glove to.
void cStandGoal::SetBase(int base)
{
    mBase = base;
}

// Sets the base and a point by it to hold the glove to.
void cStandGoal::SetBasePoint(int base, const COORD3& point)
{
    mPoint = point;
    mHasPoint = 1;
    SetBase(base);
}

// Once the last animation has blended out: keeps a fielder's eyes on the ball, turns the player to
// the way the goal faces, and stands them in the pose.
int cStandGoal::Update(cPlayer* player)
{
    if (player->mNodes618[0]->GetPreviousAnimationKind() == 0) {
        if (mPose == kPoseUnset)
            mPose = GetPose();
        if (player->mSlot >= 0 && player->mSlot <= 8)
            WatchBall(player->mScene, player, 0);
        if (mTurning == 1)
            TurnToFacing(player);
        if (mTurning == -1 || mTurning == 0)
            StandInPose(player);
    }
    return 1;
}

// Stands the player in the pose.
void cStandGoal::StandInPose(cPlayer* player)
{
    mTurnStarted = 0;
    cAnimationNode* node = player->mNodes618[0];
    bool isOff = false;
    unsigned int kind = node->mKindId;
    unsigned int animation = GetAnimation(player, mPose);
    float facing = 0.0f;
    float turn = 0.0f;
    if (mHasDirection) {
        facing = GetFacing(player);
        turn = AngleBetween(player->mNodes618[0]->GetHeading(), facing);
        float tolerance = GetTurnTolerance();
        isOff = Abs(turn) > tolerance + 2.5f * (3.141593f / 180.0f);
        if (animation == 0xBC3E4517 && isOff) {
            if (kind == 0xB4F5C907) {
                mTurning = 1;
                return;
            }
            animation = 0xEA68D008;
        }
    }
    float fraction = GetPaceFraction();
    if ((mPose == kPoseStand || mPose == kPoseStandOutfield) && kind == 0xEA68D008) {
        float last = player->mChooserValues.Get(kValue12);
        if (fraction != last) {
            player->mChooserValues.SetValue(kValue12, fraction);
            node->RepeatState();
        }
    }
    bool hasBall = false;
    if (mPace > kPaceJog)
        hasBall = player->mScene->mBall->mAttachedPlayer == player;
    player->mChooserValues.SetInUse(kValue15, hasBall);
    player->mChooserValues.SetValue(kValueDiveDirection, facing);
    bool started = false;
    if (mStage <= 2 && !IsAnimationCode24(player, 0) && !IsAnimationCode22Or25(player, 0)
        && !IsAnimationCode23Or26(player, 0) && !IsAnimationCode27(player, 0)
        && player->mScene->mBall->mAttachedPlayer != player) {
        switch (kind) {
        case 0x07CBFA4B:
        case 0x0C0032D1:
        case 0x1F8D6080:
        case 0x34CFAED1:
        case 0x36E74862:
        case 0x512ADB3C:
        case 0x7BF65171:
        case 0x8249F53C:
        case 0x8C1988B6:
        case 0x9CEA8000:
        case 0xDB7AB022:
        case 0xE433AA50:
        case 0xE9868307:
        case 0xEE1B6C46:
        case 0xF4318E1D:
        case 0xFA01EA4A:
            node->StartState(animation, 4.0f, 0);
            started = true;
            break;
        }
    }
    if (mHasDirection)
        player->mChooserValues.SetValue(kValue19, turn);
    else
        player->mChooserValues.SetValue(kValue19, 0.0f);
    float speed = player->GetSpeed();
    speed = CLAMP(speed, 0.75f * 39.37008f, 500.0f);
    player->mChooserValues.SetValue(kValue23, speed);
    player->mChooserValues.SetValue(kValue09, -1.0f);
    if (!node->HasAbsoluteTranslation()) {
        COORD3 angles = gZeroCoord3;
        angles.y = facing;
        player->SetVec32C(angles);
    }
    if (!started)
        node->SetState(animation, false, 0);
    kind = node->mKindId;
    if (kind == animation) {
        RaiseStage(4);
        if (mPose == kPoseHoldGlove) {
            player->ClearPos93C();
            float distance = FlatLengthSquared(
                Subtract(player->GetGroundPosition(), GetBasePosition(mBase)));
            if (distance < 60.0f * 60.0f) {
                player->mInt938 = 1;
                player->SetPos948(GetPoint());
            } else {
                player->ClearPos948();
            }
        }
        if (mHasDirection && isOff) {
            if (mPose == kPoseMound)
                animation = 0xEA68D008;
            node->SetState(animation, false, 0);
            mTurning = 1;
        }
    }
}

// Turns the player on the spot to the way the goal faces, and ends the turn once they are close
// enough to it.
void cStandGoal::TurnToFacing(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    if (node->GetPreviousAnimationKind() != 0)
        return;
    if (!mHasDirection) {
        mTurning = 0;
        return;
    }
    float facing = GetFacing(player);
    float turn = AngleBetween(player->mNodes618[0]->GetHeading(), facing);
    unsigned int kind = node->mKindId;
    switch (kind) {
    case 0x0E42832C:
    case 0x7942CA79:
    case 0x7A3DB77D:
    case 0x8BE34829:
    case 0xEA68D008:
    case 0xEFF17291:
    case 0xFFE46816:
        break;
    case 0xB4F5C907:
        if (mPose == kPoseHoldGlove) {
            mTurning = 0;
            return;
        }
        break;
    case 0xF90D27A1:
        if (mPose != kPoseHoldGlove) {
            mTurning = 0;
            return;
        }
        break;
    default:
        mTurning = 0;
        return;
    }
    if (!mTurnStarted && kind != 0xB4F5C907 && kind != 0xF90D27A1) {
        player->mChooserValues.SetValue(kValue09, -1.0f);
        player->mChooserValues.SetValue(kValue16, turn);
        player->mChooserValues.SetValue(kValue17, 0.0f);
        bool hasBall = false;
        if (mPace != kPaceWalk && mPace != kPaceJog)
            hasBall = player->mScene->mBall->mAttachedPlayer == player;
        player->mChooserValues.SetInUse(kValue15, hasBall);
        player->mChooserValues.SetValue(kValueDiveDirection, facing);
    }
    float tolerance = GetTurnTolerance();
    if (Abs(turn) < tolerance - 2.5f * (3.141593f / 180.0f) || node->GetAnimationTime(0) > 0.95f) {
        COORD3 angles = gZeroCoord3;
        angles.y = facing;
        player->SetVec32C(angles);
        mTurning = 0;
        return;
    }
    if (kind == 0xEFF17291 || kind == 0x8BE34829) {
        float heading = player->mNodes618[0]->GetHeading();
        float left = AngleBetween(facing, heading);
        float part = 3.141593f / 180.0f / Abs(left);
        part = CLAMP(part, 0.05f, 0.2f);
        float next = heading + part * left;
        player->SetWrappedHeading(next);
        return;
    }
    unsigned int animation = GetTurnAnimation(player, mPose);
    player->ClearPos948();
    if (animation == 0xB4F5C907 && player->mSlot >= kSlotBatter
        && player->mSlot <= kSlotRunnerThird) {
        float distance = 0.0f;
        int base = player->GetNearestBase(&distance);
        if (distance < 24.0f * 24.0f) {
            player->mInt938 = 1;
            player->SetPos948(kBasePositions[base]);
        }
    }
    if (kind != animation && node->GetPreviousAnimationKind() == 0) {
        cChooseTarget target(player);
        float time;
        COORD3 endAngles;
        int answer = node->PlayAhead(&target, animation, gEndEvent, &time, 0, 0, 0, &endAngles,
                                     0, cAnimationNode::kMoveState);
        if (answer & cAnimationNode::kReached) {
            int frames = (int)(float)floor(time * 60.0f / gFrameStep + 0.5f);
            if (frames > 0) {
                float off = AngleBetween(facing, endAngles.y);
                player->TurnBy(off / frames, frames);
            }
        }
    }
    node->SetState(animation, false, 0);
    if (kind == animation) {
        mTurnStarted = 1;
        if (mPose == kPoseHoldGlove) {
            player->ClearPos93C();
            float distance = FlatLengthSquared(
                Subtract(player->GetGroundPosition(), GetBasePosition(mBase)));
            if (distance < 60.0f * 60.0f) {
                player->mInt938 = 1;
                player->SetPos948(GetPoint());
            } else {
                player->ClearPos948();
            }
        }
    }
}

// The way the player is to face: along the goal's direction. Holding the glove has a turn away from
// it, the other way round for a left-hander, but the turn is zero.
float cStandGoal::GetFacing(cPlayer* player)
{
    float facing = GetHeading(mDirection);
    if (mPose == kPoseHoldGlove) {
        float turn = 0.0f;
        if (player->IsLeftHandedThrower())
            turn = -turn;
        facing -= turn;
    }
    return facing;
}

// The animation for a pose. A batter in the box takes the one for what the pitch is doing, a
// fielder at a base moves the glove to the throw's point, and a player whose last animation has not
// ended keeps it in the plain poses.
unsigned int cStandGoal::GetAnimation(cPlayer* player, int pose)
{
    cAnimationNode* node = player->mNodes618[0];
    unsigned int kind = node->mKindId;
    unsigned int over = node->mUnk83C;
    unsigned int animation;
    switch (pose) {
    case kPoseMound:
        animation = 0xFFE46816;
        break;
    case kPoseBat: {
        cBallActor* ball = player->mScene->mBall;
        if (ball->mAction == 2) {
            COORD3 position = ball->GetPosition();
            position.y = 0.0f;
            float distance = LengthSquared(Subtract(position, kBasePositions[3]));
            if (distance < 9216.0f) {
                animation = 0x0AB6992B;
            } else {
                float flight = ball->mFlightTime;
                float time = ball->GetPlateTime();
                if (player->mScene->mUnk700->mUnk3A4->mOffer.CountsAsSwing() || flight > time)
                    animation = 0x94C34DBD;
                else
                    animation = 0x18A18DEB;
            }
        } else {
            animation = 0x94C34DBD;
        }
        break;
    }
    case kPose6:
        animation = 0xEFF17291;
        break;
    case kPoseCatcherStand:
        animation = 0x0AA2B889;
        break;
    case kPoseCatcherCrouch:
        animation = 0x63A1DF0F;
        break;
    case kUmpirePoseCrouch:
        animation = 0x180E3998;
        break;
    case kUmpirePoseStand:
        animation = 0x7A3DB77D;
        break;
    case kPoseRunner:
        animation = 0x0E42832C;
        break;
    case kPoseRunnerBack:
        animation = 0x8BE34829;
        break;
    case kPoseHoldGlove:
        if (kind == 0xFA52B1B5 || kind == 0xA84A0C58 || kind == 0xF90D27A1 || kind == 0x7942CA79) {
            animation = 0x7942CA79;
        } else {
            animation = 0xFA52B1B5;
            player->SetPos948(GetPoint());
        }
        break;
    case kPoseRest:
        if (kind == 0xEA68D008 || over == 0xACA0284C)
            animation = 0xACA0284C;
        else
            animation = 0xEA68D008;
        break;
    case kPoseReady:
    case kPoseReadyOutfield:
        animation = 0xBC3E4517;
        break;
    case kPoseStand:
    case kPoseStandOutfield:
    default:
        animation = 0xEA68D008;
        break;
    }
    if (IsAnimationCode12(player, 0)
        && (pose == kPoseStand || pose == kPoseStandOutfield || pose == kPoseRest))
        animation = over;
    return animation;
}

// The animation that turns the player on the spot into a pose.
unsigned int cStandGoal::GetTurnAnimation(cPlayer*, int pose)
{
    unsigned int animation = 0xB4F5C907;
    if (pose == kPoseHoldGlove)
        animation = 0xF90D27A1;
    return animation;
}

// Whether the player stands at the plate waiting for a pitch.
int IsBatterAnimationKind(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    return node->mKindId == 0x94C34DBD;
}

// The goal's pose, or the one for the player's place on the field when it was given none.
int cStandGoal::GetPose() const
{
    int pose = mPose;
    if (pose == kPoseUnset) {
        switch (GetMovementRequestOwner(this)->mSlot) {
        case 0:
            pose = kPoseMound;
            break;
        case 9:
            if (GetMovementRequestOwner(this)->mSafeTime == 0.0f) {
                pose = kPoseBat;
                break;
            }
            // Falls through: a batter who is safe on a base stands like a runner.
        case 10:
        case 11:
        case 12:
        case 18:
            pose = kPoseRunner;
            break;
        case 1:
            pose = kPoseCatcherStand;
            break;
        case 6:
        case 7:
        case 8:
            pose = kPoseStandOutfield;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        default:
            pose = kPoseStand;
            break;
        }
    }
    return pose;
}

// The point the glove is held to: the one given, or the base.
COORD3 cStandGoal::GetPoint() const
{
    if (mHasPoint == 1)
        return mPoint;
    return kBasePositions[mBase];
}

// How far off the way the goal faces the player may stand, in radians.
float cStandGoal::GetTurnTolerance() const
{
    float tolerance = 3.141593f / 8.0f;
    if (mPose == kPoseHoldGlove)
        tolerance = 3.141593f / 36.0f;
    if (mPace == kPaceJog)
        tolerance *= 2.0f;
    return tolerance;
}

// Plans the turn to the way the goal faces when the player is too far off it, and then the pose.
void cStandGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                     COORD3* points, int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    if (mPose == kPoseUnset)
        mPose = GetPose();
    if (mHasDirection) {
        float heading = 0.0f;
        GetStart(player, target, 0, &heading, 0, 0, 0, 0);
        float facing = GetFacing(player);
        float turn = AngleBetween(heading, facing);
        float tolerance = GetTurnTolerance();
        if (Abs(turn) > tolerance) {
            player->mChooserValues.SetValue(kValue09, -1.0f);
            player->mChooserValues.SetValue(kValue16, turn);
            player->mChooserValues.SetValue(kValue17, 0.0f);
            bool hasBall = false;
            if (mPace != kPaceWalk && mPace != kPaceJog)
                hasBall = player->mScene->mBall->mAttachedPlayer == player;
            player->mChooserValues.SetInUse(kValue15, hasBall);
            player->mChooserValues.SetValue(kValueDiveDirection, facing);
            float turnTime = 0.0f;
            cAnimationState state;
            state.mFlags = 0;
            player->mNodes618[0]->PlayAhead(&state, 0xB4F5C907, gEndEvent, &turnTime, 1);
            target->AddPlanTime(turnTime);
            target->Face(facing);
        }
    }
    unsigned int animation = GetAnimation(player, mPose);
    int flags = 0;
    float left = 0.0f;
    if (time >= 0.0f) {
        left = time - target->mPlanTime;
        if (left <= 0.0f) {
            target->EndAt(time);
            if (points) {
                for (int i = 0; i < pointCount; i++)
                    points[i] = target->GetPoint();
            }
            return;
        }
        flags = 0x20;
    }
    player->mNodes618[0]->PlayAhead(target, animation, gStartEvent, &left, pointCount, selection,
                                    points, 0, 0, flags | 2);
    target->mUnkD8 = 1;
    target->SetSpeed(0.0f);
    target->SetAnimationCode(3);
    target->AddPlanTime(left);
}

// Whether another goal asks for the same pose. The goal then takes over the direction it gives.
bool cStandGoal::HasSameGoal(const cStandGoal& other)
{
    if (GetPose() != other.GetPose() || other.mPace != mPace)
        return false;
    if (other.mHasDirection)
        SetDirection(other.GetDirection());
    return true;
}
