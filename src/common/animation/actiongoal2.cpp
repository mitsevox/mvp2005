#include "common/animation/actiongoal2.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

extern "C" {
// Stands the player in the goal's pose.
void fn_80287F00(cActionGoalUnk2* goal, cPlayer* player);
// Turns the player to the way the goal faces.
void fn_80288658(cActionGoalUnk2* goal, cPlayer* player);
}

// Clears the common kind and this payload's update state.
void cActionGoal3::Reset()
{
    mEvent = 0;
    mUnk48 = 0;
}

// Hides the player. A goal told to wait first lets the current animation play to its end.
int cActionGoal3::Update(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (mUnk48 == 1 && node->GetAnimationTime(0) < 1.0f)
        return 1;
    player->SetModelNoPose(1);
    return 0;
}

// Allows the next update to apply its animation selection.
void cActionGoal11::Reset()
{
    mStarted = 0;
}

// Plays the animation from its start, once, and is done when the player is in it. In scene mode 3 the
// next action then starts in the same frame.
int cActionGoal11::Update(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (!mStarted) {
        mStarted = 1;
        if (node->mKindId == mAnimation)
            node->Unk803814A4(0.0f, mAnimation, 0);
        else
            fn_80381E9C(node, mAnimation, 0, 0);
    }
    if (node->mKindId != mAnimation)
        return 1;
    return player->mScene->mMode == 3 ? 2 : 0;
}

// Plans the animation from where the plan is to its last event, or as far as time goes.
void cActionGoal11::SelectMovement(cPlayer* player, cChooseTarget* target, int, float time,
                                   COORD3* points, int* selection, int pointCount)
{
    unsigned int event = lbl_806242B4;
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
    fn_80386188((cPlayerNode618*)player->mNodes618[0], target, mAnimation, event, &left,
                pointCount, selection, points, 0, 0, flags | 2);
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
}

// Records the key the action dispatcher uses to compare two requests.
void cActionGoal11::SetActionKey(unsigned int key)
{
    mAnimation = key;
}

// Checks whether an existing request uses the same action key.
bool cActionGoal11::HasSameActionKey(const cActionGoal11& other)
{
    return other.mAnimation == mAnimation;
}

// Starts a kind-2 action without a key or an explicit point.
void cActionGoalUnk2::Reset()
{
    mEvent = 0;
    mKey = 0;
    mUnk4C = -1;
    mUnk50 = -1;
    mPoint = gZeroCoord3;
    mHasPoint = 0;
    mUnk64 = 0;
}

// Carries the fielding setup value when there is no explicit point.
void cActionGoalUnk2::SetUnk50(int value)
{
    mUnk50 = value;
}

// Supplies a point along with the fielding setup value.
void cActionGoalUnk2::Unk80287E0C(int value, const COORD3& point)
{
    mPoint = point;
    mHasPoint = 1;
    SetUnk50(value);
}

// Once the last animation has blended out: keeps a fielder's eyes on the ball, turns the player to
// the way the goal faces, and stands them in the pose.
int cActionGoalUnk2::Update(cPlayer* player)
{
    if (((cPlayerNode618*)player->mNodes618[0])->GetPreviousAnimationKind() == 0) {
        if (mKey == 0)
            mKey = GetPose();
        if (player->mSlot >= 0 && player->mSlot <= 8)
            WatchBall(player->mScene, player, 0);
        if (mUnk4C == 1)
            fn_80288658(this, player);
        if (mUnk4C == -1 || mUnk4C == 0)
            fn_80287F00(this, player);
    }
    return 1;
}

// The way the player is to face: along the goal's direction. Pose 7 has a turn away from it, the
// other way round for a left-hander, but the turn is zero.
float cActionGoalUnk2::GetFacing(cPlayer* player)
{
    float facing = GetHeading(mDirection);
    if (mKey == 7) {
        float turn = 0.0f;
        if (player->Unk80256AC4())
            turn = -turn;
        facing -= turn;
    }
    return facing;
}

// The animation for a pose. A batter in the box takes the one for what the pitch is doing, a
// fielder at a base moves the glove to the throw's point, and a player whose last animation has not
// ended keeps it in the plain poses.
unsigned int cActionGoalUnk2::GetAnimation(cPlayer* player, int pose)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    unsigned int kind = node->mKindId;
    unsigned int over = node->mUnk83C;
    unsigned int animation;
    switch (pose) {
    case 8:
        animation = 0xFFE46816;
        break;
    case 9: {
        cBallActor* ball = player->mScene->mBall;
        if (ball->mUnk38C == 2) {
            COORD3 position = ball->GetPosition();
            position.y = 0.0f;
            float distance = LengthSquared(Subtract(position, kBasePositions[3]));
            if (distance < 9216.0f) {
                animation = 0x0AB6992B;
            } else {
                float flight = ball->mFlightTime;
                float time = ball->GetUnk41C();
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
    case 6:
        animation = 0xEFF17291;
        break;
    case 12:
        animation = 0x0AA2B889;
        break;
    case 13:
        animation = 0x63A1DF0F;
        break;
    case 14:
        animation = 0x180E3998;
        break;
    case 15:
        animation = 0x7A3DB77D;
        break;
    case 10:
        animation = 0x0E42832C;
        break;
    case 11:
        animation = 0x8BE34829;
        break;
    case 7:
        if (kind == 0xFA52B1B5 || kind == 0xA84A0C58 || kind == 0xF90D27A1 || kind == 0x7942CA79) {
            animation = 0x7942CA79;
        } else {
            animation = 0xFA52B1B5;
            player->SetPos948(GetPoint());
        }
        break;
    case 5:
        if (kind == 0xEA68D008 || over == 0xACA0284C)
            animation = 0xACA0284C;
        else
            animation = 0xEA68D008;
        break;
    case 3:
    case 4:
        animation = 0xBC3E4517;
        break;
    case 1:
    case 2:
    default:
        animation = 0xEA68D008;
        break;
    }
    if (IsAnimationCode12(player, 0) && (pose == 1 || pose == 2 || pose == 5))
        animation = over;
    return animation;
}

// The animation that turns the player on the spot into a pose.
unsigned int cActionGoalUnk2::GetTurnAnimation(cPlayer*, int pose)
{
    unsigned int animation = 0xB4F5C907;
    if (pose == 7)
        animation = 0xF90D27A1;
    return animation;
}

// Whether the player stands at the plate waiting for a pitch.
int IsBatterAnimationKind(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    return node->mKindId == 0x94C34DBD;
}

// The goal's pose, or the one for the player's place on the field when it was given none.
int cActionGoalUnk2::GetPose() const
{
    int pose = mKey;
    if (pose == 0) {
        switch (GetMovementRequestOwner(this)->mSlot) {
        case 0:
            pose = 8;
            break;
        case 9:
            if (GetMovementRequestOwner(this)->mSafeTime == 0.0f) {
                pose = 9;
                break;
            }
            // Falls through: a batter who is safe on a base stands like a runner.
        case 10:
        case 11:
        case 12:
        case 18:
            pose = 10;
            break;
        case 1:
            pose = 12;
            break;
        case 6:
        case 7:
        case 8:
            pose = 2;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        default:
            pose = 1;
            break;
        }
    }
    return pose;
}

// The point the glove is held to: the one given, or the base.
COORD3 cActionGoalUnk2::GetPoint() const
{
    if (mHasPoint == 1)
        return mPoint;
    return kBasePositions[mUnk50];
}

// How far off the way the goal faces the player may stand, in radians.
float cActionGoalUnk2::GetTurnTolerance() const
{
    float tolerance = 3.141593f / 8.0f;
    if (mKey == 7)
        tolerance = 3.141593f / 36.0f;
    if (mUnk38 == 1)
        tolerance *= 2.0f;
    return tolerance;
}

// Plans the turn to the way the goal faces when the player is too far off it, and then the pose.
void cActionGoalUnk2::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                     COORD3* points, int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    if (mKey == 0)
        mKey = GetPose();
    if (mHasDirection) {
        float heading = 0.0f;
        GetStart(player, target, 0, &heading, 0, 0, 0, 0);
        float facing = GetFacing(player);
        float turn = AngleBetween(heading, facing);
        float tolerance = GetTurnTolerance();
        if (Abs(turn) > tolerance) {
            player->mRecord734.SetValue(kValue09, -1.0f);
            player->mRecord734.SetValue(kValue16, turn);
            player->mRecord734.SetValue(kValue17, 0.0f);
            int hasBall = 0;
            if (mUnk38 != 0 && mUnk38 != 1)
                hasBall = player->mScene->mBall->mAttachedPlayer == player;
            player->mRecord734.SetInUse(kValue15, hasBall);
            player->mRecord734.SetValue(kValueDiveDirection, facing);
            float turnTime = 0.0f;
            cAnimationState state;
            state.mFlags = 0;
            fn_80386110((cPlayerNode618*)player->mNodes618[0], &state, 0xB4F5C907, lbl_806242B4,
                        &turnTime, 1);
            target->AddPlanTime(turnTime);
            target->Face(facing);
        }
    }
    unsigned int animation = GetAnimation(player, mKey);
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
    fn_80386188((cPlayerNode618*)player->mNodes618[0], target, animation, lbl_806242B0, &left,
                pointCount, selection, points, 0, 0, flags | 2);
    target->mUnkD8 = 1;
    target->SetSpeed(0.0f);
    target->SetAnimationCode(3);
    target->AddPlanTime(left);
}

// Whether another goal asks for the same pose. The goal then takes over the direction it gives.
bool cActionGoalUnk2::HasSameGoal(const cActionGoalUnk2& other)
{
    if (GetPose() != other.GetPose() || other.mUnk38 != mUnk38)
        return false;
    if (other.mHasDirection)
        SetDirection(other.GetDirection());
    return true;
}
