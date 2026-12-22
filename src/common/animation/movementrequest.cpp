#include "common/animation/movementgoal.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/catchgoal.h"
#include "common/animation/movegoal.h"
#include "common/animation/userpickupballgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/ai/physics/ball.h"
#include "common/ai/umpire/umpireai.h"

extern "C" {
int fn_80386110(cPlayerNode618* node, cAnimationState* state, unsigned int animation,
                unsigned int event, float* time, int flags);
void fn_8038614C(cPlayerNode618* node, cAnimationState* state, unsigned int animation,
                 unsigned int event, float* time, COORD3* position, COORD3* angles, COORD3*,
                 int flags);
void fn_80249958(cPlayer* player, COORD3 point, float duration, int);
bool fn_80381E9C(cPlayerNode618* node, unsigned int animation, bool, unsigned int);
int fn_8033E958(const char* format, ...);
// The point on the line from start to end nearest to point.
COORD3 fn_80379530(const COORD3* start, const COORD3* end, const COORD3* point, float, float, int);
}

extern unsigned int lbl_806242B0;
extern float lbl_8061E6A0;
extern float lbl_8061E6A4;
extern float lbl_8061E6A8;
extern signed char lbl_806EF9C7;    // the hips node
extern signed char lbl_8061EC9C[];  // the nodes a move is measured by

// The larger of a and b.
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static inline float Abs(float x) {
    return fabsf(x);
}

static inline float FlatDistanceSquared(const COORD3& a, const COORD3& b) {
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

static inline bool IsSamePoint(const COORD3& a, const COORD3& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Ties the goal to its action and clears what it was asked for.
void cMovementRequest::Reset(cPlayerAction* action)
{
    mAction = action;
    mUnk34 = 2;
    mHasDestination = 0;
    mHasDirection = 0;
    mUnk30 = 0;
    mUnk38 = 2;
    mUnk3C = -1;
    mUnk40 = 5;
    mUnk0C = 0;
    mMovement = &action->mMovement;
    mMovement->mGoal = this;
    mTimeCache = &action->mTimeCache;
}

// Asks for a direction to end up facing. A zero vector asks for none.
void cMovementRequest::SetDirection(COORD3 direction)
{
    mDirection = direction;
    mHasDirection = direction.x != 0.0f || direction.z != 0.0f || direction.y != 0.0f;
}

// Returns the action after the owning action, when there is one.
cPlayerAction* cMovementRequest::GetNextAction()
{
    if (mAction != 0)
        return mAction->mNext;
    return 0;
}

// Gets the player that owns this movement request.
extern "C" cPlayer* GetMovementRequestOwner(cMovementRequest* request)
{
    return request->mAction->mOwner;
}

// Follows the request's owning action to the scene containing its player.
extern "C" cScene* GetMovementRequestScene(cMovementRequest* request)
{
    return request->mAction->mOwner->mScene;
}

// The setup value 0 to 4 as a part of a whole, by quarters.
float cMovementRequest::GetUnk38Fraction()
{
    float fraction = 0.0f;
    switch (mUnk38) {
    case 0:
        fraction = 0.0f;
        break;
    case 1:
        fraction = 0.25f;
        break;
    case 2:
        fraction = 0.5f;
        break;
    case 3:
        fraction = 0.75f;
        break;
    case 4:
        fraction = 1.0f;
        break;
    }
    return fraction;
}

// Measures an animation played from its first frame at the origin: when the event comes, and
// where the player has moved and turned to by then.
void cMovementRequest::MeasureFromStart(cPlayer* player, unsigned int animation, unsigned int event,
                                        float* time, COORD3* position, COORD3* angles, int option)
{
    cAnimationState state;
    state.mTransform.m = kIdentityMatrix;
    state.mKindId = animation;
    state.mTime = 0.0f;
    state.mFlags = cAnimationState::kHasTransform | cAnimationState::kHasTime
                 | cAnimationState::kHasKind;
    int flags = option ? 4 : 0;
    fn_8038614C((cPlayerNode618*)player->mNodes618[0], &state, animation, event, time, position,
                angles, 0, flags | 1);
}

// The same from where the player stands and faces now, so the place it gives is on the field.
int cMovementRequest::MeasureFromPlayer(cPlayer* player, unsigned int animation, unsigned int event,
                                        float* time, COORD3* position, float* heading, int option)
{
    cAnimationState state;
    float turn = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
    float sine = sinf(turn);
    float cosine = cosf(turn);
    state.mTransform = *player->GetCachedTransform();
    state.mTransform.m.m44[0][0] = cosine;
    state.mTransform.m.m44[0][1] = 0.0f;
    state.mTransform.m.m44[0][2] = -sine;
    state.mTransform.m.m44[1][0] = 0.0f;
    state.mTransform.m.m44[1][1] = 1.0f;
    state.mTransform.m.m44[1][2] = 0.0f;
    state.mTransform.m.m44[2][0] = sine;
    state.mTransform.m.m44[2][1] = 0.0f;
    state.mTransform.m.m44[2][2] = cosine;
    state.mKindId = animation;
    state.mTime = 0.0f;
    state.mFlags = cAnimationState::kHasTransform | cAnimationState::kHasTime
                 | cAnimationState::kHasKind;
    int flags = option ? 4 : 0;
    int result = fn_80386110((cPlayerNode618*)player->mNodes618[0], &state, animation, event, time,
                             flags | 2);
    if (position)
        *position = state.GetPosition();
    if (heading)
        *heading = state.GetHeading();
    return result;
}

// Fills in body points without an animation to read them from: the first a yard above the
// target, the others on the ground under it.
void cMovementRequest::FillPoints(cChooseTarget* target, int count, int* selection, COORD3* points)
{
    if (points) {
        points[0] = target->GetPoint();
        points[0].y = 36.0f;
        for (int i = 1; i < count; i++) {
            points[i].x = points[0].x;
            points[i].y = 0.0f;
            points[i].z = points[0].z;
        }
    }
}

// Gives what a move starts from: the planned position when there is one, else the player as it
// is now. The caller leaves out what it does not need.
void cMovementRequest::GetStart(cPlayer* player, cChooseTarget* target, COORD3* position,
                                float* heading, float* speed, int* animationCode,
                                unsigned int* kind, unsigned int* previousKind)
{
    if (target) {
        if (position) {
            COORD3 point = target->GetPoint();
            point.y = 0.0f;
            *position = point;
        }
        if (heading)
            *heading = target->GetAngle();
        if (speed)
            *speed = target->mSpeed;
        if (animationCode)
            *animationCode = target->mAnimationCode;
    } else {
        if (position)
            *position = player->GetGroundPosition();
        if (heading)
            *heading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
        if (speed)
            *speed = player->GetSpeed();
        if (animationCode)
            *animationCode = ((cPlayerNode618*)player->mNodes618[0])->mAnimationCode;
    }
    if (kind || previousKind) {
        if (target && (target->mFlags & cAnimationState::kHasKind)) {
            if (kind)
                *kind = target->mKindId;
            if (previousKind)
                *previousKind = 0;
        } else {
            cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
            if (kind)
                *kind = node->mKindId;
            if (previousKind)
                *previousKind = node->GetPreviousAnimationKind();
        }
    }
}

// Supplies the field position for a base.
extern "C" COORD3 GetMovementBasePoint(cMovementRequest*, int base)
{
    COORD3 point = GetBasePosition(base);
    return point;
}

// Has the player's head follow the ball during a play. Before the ball is hit, all but
// slots 1 and 14 look over home plate, and the head goes back to normal when the play is over.
void cMovementRequest::WatchBall(cScene* scene, cPlayer* player, int options)
{
    if (scene->mMode == 1)
        return;
    if (player->Unk8024D4C0())
        return;
    int calling = scene->mUnk700->mUmpireAI->IsBallCallTimerRunning();
    int moving = scene->mBall->Unk8018AD2C();
    int inPlay = scene->mUnk700->mUmpireAI->GetBallPutInPlay();
    int slot = player->mSlot;
    if (calling || !moving) {
        if (player->mFlagB3C_3) {
            fn_80249B40(player, 0, 0.2f, 0, 0);
            player->SetFlagB3C3(0);
        }
    } else if (player->mInt450 == 0) {
        player->SetFlagB3C3(1);
        cBallActor* ball = scene->mBall;
        if (ball->mUnk38C == 3 && (cPlayer*)ball->mUnk374 != player) {
            fn_80249958(player, ball->mUnk3D0, 0.2f, 0);
        } else if (inPlay == 0 && slot != 1 && slot != 14) {
            COORD3 point = gZeroCoord3;
            point.y = 36.0f;
            fn_80249958(player, point, 0.2f, 0);
        } else {
            float duration = 0.2f;
            if (ball->mUnk38C == 1 && slot != 1 && slot != 14)
                duration = 0.001f;
            player->SetSceneBallTransition(duration, options);
        }
    }
}

// Tells whether another fielder in slots 2 to 8 is within 25 feet of the point.
int cMovementRequest::IsTeammateNear(cPlayer* player, const COORD3& point)
{
    int near = 0;
    if (GetMovementRequestScene(this)->mMode == 9)
        return 0;
    int ownSlot = player->mSlot;
    cScene* scene = player->mScene;
    for (int slot = 2; slot <= 8; slot++) {
        if (slot != ownSlot) {
            COORD3 position = scene->GetPlayer(slot)->GetPosition();
            const float feet = 25.0f;
            if (FlatLengthSquared(Subtract(position, point)) < (feet * 12.0f) * (feet * 12.0f)) {
                near = 1;
                break;
            }
        }
    }
    return near;
}

// Tests whether the player's slot can identify a batter-runner or runner.
bool cMovementRequest::IsRunner(const cPlayer* player)
{
    return IsRunnerSlot(player->mSlot);
}

// Includes the batter-runner and all three runner slots.
bool cMovementRequest::IsRunnerSlot(int slot)
{
    return (unsigned int)(slot - 9) <= 3;
}

// Gives what the player is told to watch, which is the ball unless something else was set.
cSceneObject* cMovementRequest::GetWatchedObject(cPlayer* player)
{
    if (player->mInt908)
        return (cSceneObject*)player->mInt908;
    return player->mScene->mBall;
}

// Works out where one more step the way the player is heading takes it, and how far it has to
// turn from there to face the point it is going to. Runners take longer steps than fielders.
void cMovementRequest::GetStepTurn(int slot, const COORD3& from, float heading, const COORD3& to,
                                   int shortStep, float* direction, float* turn, COORD3* point)
{
    if (!direction && !turn && !point)
        return;
    float step = shortStep ? 36.0f : 60.0f;
    if (IsRunnerSlot(slot))
        step = shortStep ? 60.0f : 96.0f;
    COORD3 end = Add(from, Scale(HeadingDirection(heading), step));
    if (point)
        *point = end;
    if (turn || direction) {
        float toward = HeadingTo(end, to);
        if (direction)
            *direction = toward;
        if (turn)
            *turn = AngleBetween(toward, heading);
    }
}

// Tells whether a player in the middle of a start, a stop or a turn has to finish it first,
// because the point it is going to is too far round from where the next step ends.
int cMovementRequest::ShouldFinishTurn(cPlayer* player, cChooseTarget* target, const COORD3& from,
                                       const COORD3& to, float* direction, float* turn,
                                       int* shortStep, float limit, int* isClose)
{
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
    int isShort = 0;
    int turning = 0;
    int fromHere = 0;
    switch (kind) {
    case 0x226233BB:
    case 0x6F1772CE:
    case 0x70D3F830:
    case 0xB2F71C8B:
    case 0x1249759E:
    case 0x70D459D8:
    case 0x8782DA3E:
    case 0xBE466D2B:
        turning = 1;
        isShort = 1;
        fromHere = 1;
        break;
    case 0x2D9F492A:
    case 0x67A49CBA:
        turning = 1;
        isShort = 0;
        fromHere = 1;
        break;
    case 0x88FFB3F9:
    case 0x998C3D11:
        turning = 1;
        isShort = 0;
        fromHere = 0;
        break;
    case 0x858075AA:
    case 0x44D39191:
    case 0x3453C76B:
    case 0xA713FF5B:
    case 0xC80FAE8B:
    case 0xCA0C5FC1:
    case 0xECC40882:
        turning = 1;
        isShort = 1;
        fromHere = 0;
        break;
    }
    if (IsAnimationCode24(player, target)) {
        turning = 1;
        isShort = 1;
        fromHere = 1;
    }
    if (turning) {
        if (shortStep)
            *shortStep = isShort;
        if (!fromHere) {
            COORD3 endPosition;
            COORD3 endAngles;
            float time;
            cChooseTarget end;
            if (target)
                end.Set(target);
            else
                end.Set(player);
            fn_8038614C((cPlayerNode618*)player->mNodes618[0], &end, kind, lbl_806242B4, &time,
                        &endPosition, &endAngles, 0, 2);
            position = endPosition;
            heading = endAngles.y;
        }
        COORD3 point;
        float change;
        GetStepTurn(player->mSlot, position, heading, to, isShort, direction, &change, &point);
        if (turn)
            *turn = change;
        if (FlatDistanceSquared(point, to) < 14400.0f) {
            if (isClose)
                *isClose = 1;
        } else {
            float most = limit;
            if (FlatDistanceSquared(point, from) < 14400.0f)
                most = MAX(limit, 1.5707964f);
            if (Abs(change) > most)
                return 1;
        }
    }
    return 0;
}

// Sorts a loose ball under a foot high by its speed: 1 barely rolling, 2 slow, 3 medium (not for
// outfielders). 0 is a ball that is faster, higher or held.
int cMovementRequest::GetRollingSpeedKind(cPlayer* player, cBallActor* ball, float time)
{
    if (ball->mAttachedPlayer == 0) {
        float height = ball->Unk8018959C(time).y;
        if (height < 12.0f) {
            float crawl = (lbl_8061E6A0 * 17.6f) * (lbl_8061E6A0 * 17.6f);
            float slow = (lbl_8061E6A4 * 17.6f) * (lbl_8061E6A4 * 17.6f);
            float medium = (lbl_8061E6A8 * 17.6f) * (lbl_8061E6A8 * 17.6f);
            COORD3 velocity = ball->Unk80189618(time);
            float speed = DotProduct(velocity, velocity);
            if (speed < crawl)
                return 1;
            if (speed < slow)
                return 2;
            if (!player->IsOutfieldSlot() && speed >= slow && speed < medium)
                return 3;
        }
    }
    return 0;
}

// Tells whether one direction is well off to the side or back while the other is nearly ahead.
bool cMovementRequest::IsBehind(float heading, float other, float third)
{
    if (Abs(AngleBetween(other, heading)) > 0.7853982f
        && Abs(AngleBetween(third, heading)) < 0.3926991f)
        return true;
    return false;
}

// Plays a tag on the runner, if one fits.
unsigned int cMovementRequest::TryTag(cPlayer* player, cPlayer* runner, int catchTag, int tag,
                                      int reach)
{
    return PlayTag(player, runner, catchTag, tag, reach);
}

// Reaches for the runner with the ball, on top of what the fielder is doing. The tag goes low
// for a sliding runner. When the runner is still short of the base, a longer reach is tried
// first. Returns the animation played, or 0.
unsigned int cMovementRequest::PlayTag(cPlayer* player, cPlayer* runner, int catchTag, int tag,
                                       int reach)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    unsigned int playing = node->mUnk83C;
    if (player->mIntAE8 == 0 && runner && runner->mModelNoPose == 0 && playing != 0x8CFF6EBE
        && playing != 0xC7BBCB74 && playing != 0x7455EBC7 && playing != 0x2F83EEFC
        && playing != 0x7BEFBEB9 && playing != 0x15EA1EBD && playing != 0xA87C30D2
        && playing != 0x4F7CB175 && playing != 0x9EF2CB16) {
        cAnimationState state;
        float time;
        state.mFlags = cAnimationState::kHasTransform;
        fn_80386110(node, &state, 0xDEFC48CE, lbl_806242B0, &time, 0);
        if (time > 0.0f)
            return 0;
        COORD3 position = player->GetPosition();
        COORD3 runnerPosition = runner->GetPosition();
        cPlayerAction* actions = runner->mActions;
        int sliding = actions && (IsAnimationCode14Or19(runner, 0) || actions->IsSliding(0));
        // The tag for a feet-first slide is never played, as this stays 0.
        int feetFirst = 0;
        if (sliding)
            feetFirst = 0;
        int atBase = 0;
        int far = 0;
        if (reach && tag) {
            int base = runner->Unk80255028();
            if (base != -1) {
                float past = 6.0f;
                float feet = 4.0f;
                float near = 3.0f;
                COORD3 basePosition = GetBasePosition(base);
                COORD3 direction = Normalize(Subtract(basePosition, runnerPosition));
                AddTo(basePosition, Scale(direction, past));
                COORD3 front = Subtract(basePosition, Scale(Scale(direction, feet), 12.0f));
                if (FlatDistanceSquared(position, front) > (feet * 12.0f) * (feet * 12.0f)) {
                    atBase = 1;
                    if (!IsAnimationCode10(runner, 0))
                        far = 1;
                } else {
                    int between = 0;
                    float distance = fn_8037AC20(&position, &runnerPosition, &basePosition, 1,
                                                 &between);
                    if (!between || distance > (feet * 12.0f) * (feet * 12.0f)) {
                        atBase = 1;
                        if (!IsAnimationCode10(runner, 0)
                            && (!between || distance > (near * 12.0f) * (near * 12.0f)))
                            far = 1;
                    }
                }
            }
        }
        player->mInt928 = (int)runner;
        bool played = false;
        cChooseCache& cache = gChooseCache;
        if (!cache.FindOwner(player)) {
            if (tag) {
                if (sliding) {
                    played = fn_80381E9C(node, 0x7BEFBEB9, 1, 0);
                    if (feetFirst && !played)
                        played = fn_80381E9C(node, 0x2F83EEFC, 1, 0);
                    if (!played)
                        played = fn_80381E9C(node, 0x7455EBC7, 1, 0);
                    if (atBase && !played)
                        played = fn_80381E9C(node, 0x15EA1EBD, 1, 0);
                } else if (far) {
                    played = fn_80381E9C(node, 0x4F7CB175, 1, 0);
                    if (atBase && !played)
                        played = fn_80381E9C(node, 0xA87C30D2, 1, 0);
                } else {
                    played = fn_80381E9C(node, 0x9EF2CB16, 1, 0);
                    if (atBase && !played)
                        played = fn_80381E9C(node, 0x15EA1EBD, 1, 0);
                }
            }
            if (!played && catchTag) {
                played = fn_80381E9C(node, 0x8CFF6EBE, 1, 0);
                if (!played)
                    played = fn_80381E9C(node, 0xC7BBCB74, 1, 0);
            }
        }
        if (played) {
            runner->SetTimedRunAction(0.6f);
            fn_80249B40(player, 0, 0.2f, 0, 0);
            return node->mUnk83C;
        }
    }
    return 0;
}

// Tags a runner from the animation the fielder is in: early in a catch the reach follows the
// catch, and later on it is a tag of its own.
bool cMovementRequest::TagRunner(cPlayer* player, cPlayer* runner)
{
    if (!runner)
        return false;
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    unsigned int kind = node->mKindId;
    float time = node->GetAnimationTime(0);
    bool tagged;
    switch (kind) {
    case 0x3453C76B:
    case 0x44D39191:
    case 0x858075AA:
    case 0xA713FF5B:
    case 0xCA0C5FC1:
    case 0xECC40882:
        tagged = TryTag(player, runner, time > 0.4f, time <= 0.4f, 1);
        break;
    case 0x998C3D11:
        tagged = TryTag(player, runner, time < 0.3f || time > 0.7f,
                        time >= 0.3f && time <= 0.7f, 1);
        break;
    case 0x7C084C6C:
    case 0xA84A0C58:
    case 0x97F6F9F4:
    case 0xDB410FF7:
    case 0xF469A7C1: {
        int moving = 0;
        for (cPlayerAction* action = mAction; action; action = action->mNext) {
            cActionGoal13* move = action->GetPlayerMove();
            if (move && move->GetUnk48() == 0) {
                moving = 1;
                break;
            }
        }
        if (moving)
            tagged = TryTag(player, runner, 0, time >= 0.4f, 1);
        else
            tagged = TryTag(player, runner, time < 0.4f, time >= 0.4f, 1);
        break;
    }
    case 0x2D9F492A:
    case 0x67A49CBA:
    case 0x6545C691:
    case 0x6A939117:
    case 0xDDC7F61B:
        tagged = TryTag(player, runner, 1, 0, 1);
        break;
    case 0xCA50EF74:
    case 0x9FE2E6D1:
        TryTag(player, runner, 0, 1, 0);
    default:
        tagged = TryTag(player, runner, 0, 1, 1);
        break;
    }
    return tagged;
}

// Builds an empty action for the pool.
cPlayerAction::cPlayerAction()
{
    mOwner = 0;
    mSkip = 0;
}

// Gives the goal the action holds, of the class its kind stands for.
cMovementRequest* cPlayerAction::GetGoal()
{
    switch (mKind) {
    case 0: return (cActionGoal0*)mPayload;
    case 1: return (cActionGoal1*)mPayload;
    case 2: return (cActionGoalUnk2*)mPayload;
    case 3: return (cActionGoal3*)mPayload;
    case 4: return (cMovementGoal4*)mPayload;
    case 5: return (cActionGoalUnk5*)mPayload;
    case 6: return (cCatchGoal*)mPayload;
    case 7: return (cActionGoal7*)mPayload;
    case 8: return (cActionGoal8*)mPayload;
    case 9: return (cActionGoal9*)mPayload;
    case 10: return (cMoveGoal*)mPayload;
    case 11: return (cActionGoal11*)mPayload;
    case 12: return (cActionGoal12*)mPayload;
    case 13: return (cActionGoal13*)mPayload;
    case 14: return (cUserPickupBallGoal*)mPayload;
    case 15: return (cActionGoal15*)mPayload;
    case 16: return (cActionGoal16*)mPayload;
    case 17: return (cActionGoal17*)mPayload;
    }
    return (cMovementRequest*)mPayload;
}

// Prepares the goal the action's kind selects.
template <class T> static inline void ResetGoal(cPlayerAction* action, T* goal)
{
    goal->cMovementRequest::Reset(action);
    goal->Reset();
}

// Sets up the movement request and the goal for the action's kind.
void cPlayerAction::Reset()
{
    ResetGoal(this, &mMovement);
    mTimeCache.Init(mOwner);
    switch (mKind) {
    case 0: ResetGoal(this, (cActionGoal0*)mPayload); break;
    case 1: ResetGoal(this, (cActionGoal1*)mPayload); break;
    case 2: ResetGoal(this, (cActionGoalUnk2*)mPayload); break;
    case 3: ResetGoal(this, (cActionGoal3*)mPayload); break;
    case 4: ResetGoal(this, (cMovementGoal4*)mPayload); break;
    case 12: ResetGoal(this, (cActionGoal12*)mPayload); break;
    case 5: ResetGoal(this, (cActionGoalUnk5*)mPayload); break;
    case 10: ResetGoal(this, (cMoveGoal*)mPayload); break;
    case 13: ResetGoal(this, (cActionGoal13*)mPayload); break;
    case 11: ResetGoal(this, (cActionGoal11*)mPayload); break;
    case 6: ResetGoal(this, (cCatchGoal*)mPayload); break;
    case 7: ResetGoal(this, (cActionGoal7*)mPayload); break;
    case 8: ResetGoal(this, (cActionGoal8*)mPayload); break;
    case 9: ResetGoal(this, (cActionGoal9*)mPayload); break;
    case 14: ResetGoal(this, (cUserPickupBallGoal*)mPayload); break;
    case 15: ResetGoal(this, (cActionGoal15*)mPayload); break;
    case 16: ResetGoal(this, (cActionGoal16*)mPayload); break;
    case 17: ResetGoal(this, (cActionGoal17*)mPayload); break;
    }
}

// Works at the goal for one frame. A player that has no animation yet is put in its standing one.
// Returns 2 when the goal is finished.
int cPlayerAction::Update()
{
    cPlayer* player = mOwner;
    GetGoal()->RaiseUnk0C(1);
    if (!player)
        return 0;
    if (!((cPlayerNode618*)player->mNodes618[0])->mKindId) {
        fn_8033E958("Executing a goal on a player without a current state!\n");
        player->mNodes618[0]->Unk803814A4(0.0f, 0xEA68D008, 0);
    }
    if (IsFinished(player, 0))
        return 2;
    int result = 0;
    switch (mKind) {
    case 0: result = ((cActionGoal0*)mPayload)->Update(player); break;
    case 1: result = ((cActionGoal1*)mPayload)->Update(player); break;
    case 2: result = ((cActionGoalUnk2*)mPayload)->Update(player); break;
    case 3: result = ((cActionGoal3*)mPayload)->Update(player); break;
    case 4: result = ((cMovementGoal4*)mPayload)->Update(player); break;
    case 12: result = ((cActionGoal12*)mPayload)->Update(player); break;
    case 10: result = ((cMoveGoal*)mPayload)->Update(player); break;
    case 13: result = ((cActionGoal13*)mPayload)->Update(player); break;
    case 11: result = ((cActionGoal11*)mPayload)->Update(player); break;
    case 5: result = ((cActionGoalUnk5*)mPayload)->Update(player); break;
    case 6: result = ((cCatchGoal*)mPayload)->Update(player); break;
    case 7: result = ((cActionGoal7*)mPayload)->Update(player); break;
    case 8: result = ((cActionGoal8*)mPayload)->Update(player); break;
    case 9: result = ((cActionGoal9*)mPayload)->Update(player); break;
    case 14: result = ((cUserPickupBallGoal*)mPayload)->Update(player); break;
    case 15: result = ((cActionGoal15*)mPayload)->Update(player); break;
    case 16: result = ((cActionGoal16*)mPayload)->Update(player); break;
    case 17: result = ((cActionGoal17*)mPayload)->Update(player); break;
    }
    GetGoal()->RaiseUnk0C(2);
    return result;
}

// These goals keep the move being made: they give its points and leave the target as planned.
inline void cActionGoal1::SelectMovement(cPlayer*, cChooseTarget* target, int, float,
                                         COORD3* points, int* selection, int pointCount)
{
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

inline void cActionGoal3::SelectMovement(cPlayer*, cChooseTarget* target, int, float,
                                         COORD3* points, int* selection, int pointCount)
{
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

inline void cActionGoal8::SelectMovement(cPlayer*, cChooseTarget* target, int, float,
                                         COORD3* points, int* selection, int pointCount)
{
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

// Has the goal say where it leaves the player, time seconds on, or at its end when time is -1.
void cPlayerAction::SelectMovement(cChooseTarget* target, int event, float time, COORD3* points,
                                   int* selection, int pointCount)
{
    cPlayer* player = mOwner;
    switch (mKind) {
    case 0:
        ((cActionGoal0*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 1:
        ((cActionGoal1*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 2:
        ((cActionGoalUnk2*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 3:
        ((cActionGoal3*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 4:
        ((cMovementGoal4*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 12:
        ((cActionGoal12*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 10:
        ((cMoveGoal*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 13:
        ((cActionGoal13*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 11:
        ((cActionGoal11*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 5:
        ((cActionGoalUnk5*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 6:
        ((cCatchGoal*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 7:
        ((cActionGoal7*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 8:
        ((cActionGoal8*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 9:
        ((cActionGoal9*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 14:
        ((cUserPickupBallGoal*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 15:
        ((cActionGoal15*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 16:
        ((cActionGoal16*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    case 17:
        ((cActionGoal17*)mPayload)
            ->SelectMovement(player, target, event, time, points, selection, pointCount);
        break;
    }
}

// Tells whether a new action asks for what this one is doing already, so that the player can
// carry on without starting over.
int cPlayerAction::HasSameGoal(cPlayerAction* other, cPlayer* player, cChooseTarget* target)
{
    if (other && other->mOwner == mOwner && other->mKind == mKind) {
        switch (mKind) {
        case 1:
            return 0;
        case 2:
            return ((cActionGoalUnk2*)mPayload)->HasSameGoal(*(cActionGoalUnk2*)other->mPayload);
        case 0:
        case 3:
            return 1;
        case 4:
            return ((cMovementGoal4*)mPayload)
                ->HasSameMovement(*(cMovementGoal4*)other->mPayload, player, target);
        case 12:
            return ((cActionGoal12*)mPayload)->HasSameGoal((cActionGoal12*)other->mPayload, player);
        case 10:
            return ((cMoveGoal*)mPayload)->HasSameGoal((cMoveGoal*)other->mPayload, player);
        case 13:
            return ((cActionGoal13*)mPayload)
                ->HasSameAlternateMovement((cActionGoal13*)other->mPayload);
        case 11:
            return ((cActionGoal11*)mPayload)->HasSameActionKey(*(cActionGoal11*)other->mPayload);
        case 5:
            return ((cActionGoalUnk5*)mPayload)->HasSameGoal((cActionGoalUnk5*)other->mPayload);
        case 6:
            return ((cCatchGoal*)mPayload)->HasSameGoal((cCatchGoal*)other->mPayload);
        case 7:
            return ((cActionGoal7*)mPayload)->HasSameGoal(*(cActionGoal7*)other->mPayload);
        case 8:
            return 0;
        case 9:
            return ((cActionGoal9*)mPayload)->HasSameGoal((cActionGoal9*)other->mPayload);
        case 14:
            return ((cUserPickupBallGoal*)mPayload)
                ->CopyOverrides((cUserPickupBallGoal*)other->mPayload);
        case 15:
            return 0;
        case 16:
            return ((cActionGoal16*)mPayload)->HasSameGoal((cActionGoal16*)other->mPayload);
        case 17:
            return 0;
        }
    }
    return 0;
}

// Plays the list of actions ahead, up to this one or up to time seconds from now, to find where
// the player will be. The goal under way stands in for a new first action that asks for the
// same. Each action is played to its goal's own event, the last one to the event asked for.
void cPlayerAction::Predict(int event, cChooseTarget* target, float time, COORD3* points,
                            int* selection, int pointCount)
{
    cPlayer* player = mOwner;
    cPlayerAction* first = (cPlayerAction*)FindActionChainFirst(this, -1);
    cPlayerAction* current = player->mActions;
    player->mRecord734.UsePlan();
    for (cPlayerAction* action = first; action; action = action->mNext) {
        int goalEvent;
        if (time >= 0.0f || action == this)
            goalEvent = event;
        else
            goalEvent = action->GetGoal()->mEvent;
        float left = -1.0f;
        if (time >= 0.0f)
            left = time - target->mPlanTime;
        if (action == first && current
            && (current == action || current->HasSameGoal(action, player, target)))
            current->SelectMovement(target, goalEvent, left, points, selection, pointCount);
        else
            action->SelectMovement(target, goalEvent, left, points, selection, pointCount);
        if (time >= 0.0f && target->mPlanTime >= time)
            break;
        if (!target->mUnkD8 || action == this)
            break;
    }
    player->mRecord734.Restore();
}

// Follows the previous links to the start of the action list.
cPlayerAction* FindActionListHead(cPlayerAction* action, int)
{
    while (action->mPrev != 0)
        action = action->mPrev;
    return action;
}

// Finds the start of an existing action chain.
extern "C" cPlayerActionLink* FindActionChainFirst(cPlayerActionLink* link, int)
{
    while (link->mPrev)
        link = link->mPrev;
    return link;
}

// Finds the last action in a chain before it is returned to the pool.
extern "C" cPlayerActionLink* FindActionChainLast(cPlayerActionLink* link)
{
    while (link->mNext)
        link = link->mNext;
    return link;
}

// Installs the action on the player that owns it.
extern "C" void InstallOwnedAction(cPlayerAction* action)
{
    action->mOwner->SetActions(action, 0);
}

// Returns the action chain to the shared pool through its owner.
extern "C" void ReturnOwnedActionChain(cPlayerAction* action)
{
    action->mOwner->ReturnPooledActions(action);
}

// Tells when and where the player will reach the event the action's goal works towards.
int cPlayerAction::PredictEvent(float* time, COORD3* hips, COORD3* position, float* heading)
{
    return PredictEvent(GetGoal()->mEvent, time, hips, position, heading);
}

// Tells when the action's animation will reach an event, given by number, and where the player's
// hips, feet and facing are then. Returns 0 when that can not be told yet.
int cPlayerAction::PredictEvent(int event, float* time, COORD3* hips, COORD3* position,
                                float* heading)
{
    cPlayer* player = mOwner;
    if (hips) {
        hips->x = 0.0f;
        hips->y = -1000.0f;
        hips->z = 0.0f;
    }
    cChooseTarget target(player);
    if (hips) {
        COORD3 points[2];
        int selection[2] = { lbl_806EF9C7, lbl_8061EC9C[0] };
        Predict(event, &target, -1.0f, points, selection, 2);
        *hips = points[1];
    } else {
        Predict(event, &target, -1.0f, 0, 0, 0);
    }
    int done = target.GetTime(time);
    if (position)
        *position = target.GetPoint();
    if (heading)
        *heading = target.GetAngle();
    return done;
}

// Counts the supplied action and every action reached by its next link.
int CountLinkedActions(cPlayerAction* action)
{
    int count = 0;
    while (action != 0) {
        action = action->mNext;
        ++count;
    }
    return count;
}

// Tells whether the player is sliding or on its way into a slide, and which one.
int cPlayerAction::IsSliding(int* mode)
{
    cPlayerAction* action = FindActionListHead(this, -1);
    while (action && action->mSkip)
        action = action->mNext;
    if (action) {
        cMoveGoal* move = action->GetMoveGoal();
        if (move) {
            int moveMode = move->GetMode();
            if (!move->HasFlag18() && moveMode > 10 && moveMode <= 16) {
                if (mode)
                    *mode = moveMode;
                return 1;
            }
            return 0;
        }
        cActionGoal12* goal = action->GetGoal12();
        if (goal)
            return goal->IsSliding();
    }
    return 0;
}

// Tells whether there is nothing left for the action to do. Only moves can be finished before
// they start; the other goals say so themselves when they are updated.
int cPlayerAction::IsFinished(cPlayer* player, int)
{
    if (mSkip)
        return 1;
    switch (mKind) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 0;
    case 4:
        return ((cMovementGoal4*)mPayload)->IsEligible(player);
    case 10:
        return ((cMoveGoal*)mPayload)->IsFinished(player);
    case 12:
        return ((cActionGoal12*)mPayload)->IsFinished(player);
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 11:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        return 0;
    }
    return 0;
}

// Tells whether the fielder runs after the runner along the base path: it is within 8 feet of
// the line between the bases, it faces the base the runner is going to, and the runner is ahead.
int cMovementRequest::IsChasingRunner(cPlayer* fielder, cPlayer* runner)
{
    cPlayerPart58C& running = *runner;
    int base = running.Unk80255028();
    if (base == running.Unk80254EA4(0))
        return 0;
    int target = running.mTargetBase;
    if (target == 3)
        return 0;
    int from = target == base ? base + 1 : target;
    COORD3 position = fielder->GetPosition();
    COORD3 runnerPosition = runner->GetPosition();
    COORD3 fromPosition = GetBasePosition(from);
    COORD3 basePosition = GetBasePosition(base);
    COORD3 nearest = fn_80379530(&fromPosition, &basePosition, &position, 0.0f, 0.0f, 0);
    if (IsSamePoint(nearest, fromPosition) || IsSamePoint(nearest, basePosition))
        return 0;
    float distance = FlatDistanceSquared(nearest, position);
    const float limit = (8 * 12.0f) * (8 * 12.0f);
    if (distance > limit)
        return 0;
    float toBase = HeadingTo(position, basePosition);
    float difference = Abs(AngleBetween(
        toBase, ((cPlayerNode618*)fielder->mNodes618[0])->GetHeading()));
    if (difference > 0.7853982f)
        return 0;
    float fielderDistance = FlatDistanceSquared(position, basePosition);
    float runnerDistance = FlatDistanceSquared(runnerPosition, basePosition);
    return runnerDistance < fielderDistance;
}
