// Movement goals share the layout set by the retail action initializer at 0x8027A84C.
// The grouping and original file edges in animation_all are provisional.
#include "common/animation/movementgoal.h"
#include "common/animation/animationsettings.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/animation/catchgoal.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/matrixchooser.h"
#include "common/animation/playeridchooser.h"
#include "gamelib/animlib/animgraph.h"
#include "gc/exception/floatcolor.h"


extern "C" cPlayer* GetMovementRequestOwner(const cMovementRequest* request);

// Whether each set of the run list's animations has had its speeds measured, and the speeds.
int gRunSpeedsMeasured[2] = { 0, 0 };
float cGoalMovement::sRunSpeeds[2][5];
// Not 0 to draw a runner's path, for debugging.
int gDrawRunPath = 0;
// 1 to fit the turn animation to its point every frame, not only as it starts, and how much faster
// than its own speed it may play for a player short of time.
int gFitTurnAlways = 1;
float gMaxTurnRate = 3.0f;
// The same for a turn on the spot.
float gMaxFaceRate = 3.0f;
// How many frames before a runner's foot comes down it counts as landing.
float gStrideFrames = 1.0f;
// The part of the run rate a player moves at in the mode for a jog and in the one for a step.
float gJogSpeedPart = 0.9f;
float gStepSpeedPart = 0.75f;
// How a fielder keeps clear of a teammate: how far ahead they look, squared, how close the way may
// come to the teammate, in feet, and how far to the side they go, in inches.
float gAvoidRangeSquared = FEET_SQUARED(10.0f);
float gAvoidWidth = 1.5f;
float gAvoidOffset = 36.0f;
// Not 0 to have a plan start with the animation asked for last, for a player in code 10.
int gPlanCode10 = 1;

// Colours that nothing uses.
static const cFloatColor kPlanColor1(100, 0, 200, 255);
static const cFloatColor kPlanColor2(200, 0, 100, 255);

// Marks a point on the field for debugging; empty in this build.
static inline void DrawMarker(COORD3 point, const cFloatColor& color, float size) {}


// Clears the base target and options when an action starts using movement kind 4.
void cRunGoal::Reset() {
    mEvent = 2;
    mBase = -1;
    mFlag13 = mHasSpeedScale = mHasTimeToArrive = 0;
    mTimeLimit = -1.0f;
}

// Sets the movement point on the field plane in both requests.
cRunGoal* cRunGoal::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    mMovement->SetDestination(destination);
    return this;
}

// Targets a named base and updates the inner movement request.
cRunGoal* cRunGoal::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
    mMovement->SetBase(base);
    return this;
}

// Sends the player to a side's dugout, or to a point when one is given.
cRunGoal* cRunGoal::SetDugoutDestination(int side, const COORD3* point) {
    if (point) {
        SetDestination(*point);
    } else {
        COORD3 dugout = GetMovementRequestOwner(this)->mScene->mStadium->GetDugoutEntrance(side);
        SetDestination(dugout);
    }
    return this;
}

// Enables the same movement option on the action payload and its inner goal.
cRunGoal* cRunGoal::EnableFlag13() {
    mFlag13 = 1;
    mMovement->SetFlag13(mFlag13);
    return this;
}

// Supplies the same direction projected onto the field plane to both requests.
cRunGoal* cRunGoal::SetDirection(COORD3 direction) {
    direction.y = 0.0f;
    cMovementRequest::SetDirection(direction);
    mMovement->SetDirection(direction);
    return this;
}

// Has the player be there at a scene time, and no slower than their usual run. 0 or less leaves the
// time to the player.
cRunGoal* cRunGoal::SetTimeToArrive(float value) {
    if (value > 0.0f) {
        mTimeToArrive = value;
        mHasTimeToArrive = 1;
    } else {
        mHasTimeToArrive = 0;
    }
    mMovement->SetTimeToArrive(value);
    mMovement->SetLowestSpeed(GetMovementRequestOwner(this)->mFloat724);
    return this;
}

// Sets what the player's running speed is multiplied by.
cRunGoal* cRunGoal::SetSpeedScale(float value) {
    mHasSpeedScale = 1;
    mSpeedScale = value;
    mMovement->SetSpeedScale(value);
    return this;
}

// Gives the run a number of seconds, after which it ends.
cRunGoal* cRunGoal::SetTimeLimit(float value) {
    mTimeLimit = value;
    mMovement->SetTimeLimit(value);
    return this;
}

// Whether the player has come to the end of the way.
bool cRunGoal::IsFinished(cPlayer* player, cChooseTarget* target) {
    return mMovement->IsFinished(player, target);
}

// Tests the animation node selected by the inner movement request.
bool cRunGoal::IsTurning() {
    return mMovement->IsTurning();
}

// Supplies the action's setup to the inner request and keeps the resulting selection state.
int cRunGoal::Update(cPlayer* player) {
    PassPace(mPace);
    PassStartPace(mStartPace);
    PassAllowance(mAllowance);
    if ((unsigned int)player->mSlot < 9) {
        WatchBall(player->mScene, player, 0);
    }
    mMovement->Update(player);
    mStage = mMovement->mStage;
}

// Selects a movement for the animation target unless the owning action skips selection.
void cRunGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                    COORD3* points, int* selection, int pointCount) {
    if (mAction->mSkip) {
        target->mUnkD8 = 1;
    } else {
        if (event == 1) {
            event = mEvent;
        }
        PassPace(mPace);
        PassStartPace(mStartPace);
        PassAllowance(mAllowance);
        mMovement->SelectMovement(player, target, event, time, points, selection, pointCount);
    }
}

// Compares what the two actions request from the inner movement goal.
bool cRunGoal::HasSameMovement(const cRunGoal& other, cPlayer* player, cChooseTarget* target) {
    return mMovement->HasSameMovement(other.mMovement, player, target);
}

// How fast the player moves in one of the run list's animations, in inches a second, slowest first.
// The speeds are measured from the animations once, the first time anyone asks.
float GetRunAnimationSpeed(cPlayer* player, int run, int) {
    int set = 0;
    if (!gRunSpeedsMeasured[set]) {
        cState* state = cState::Find(0x2D9F492A);
        cChooser* chooser = (cChooser*)cTunablesList::Get()->FindValue(state->GetChooserListName());
        cMatrixChooser* runs;
        if (chooser->GetTypeId() == 0x42D34230) {
            runs = (cMatrixChooser*)chooser;
        } else {
            // A list for each body type: the first one's runs stand for them all.
            cSubContainer* container = (cSubContainer*)((cSignatureChooser*)chooser)->GetAnim(0);
            runs = (cMatrixChooser*)cTunablesList::Get()->FindValue(container->GetChooserListName());
        }
        runs->FindRunSpeeds(player, cGoalMovement::sRunSpeeds[set]);
        gRunSpeedsMeasured[set] = 1;
    }
    return cGoalMovement::sRunSpeeds[set][run];
}

// Initializes the inner movement selection and its optional values for a new animation action.
void cGoalMovement::Reset() {
    mFlag13 = mUseTopSpeed = mUnkFlag17 = mUnkFlag15 = mUnkFlag14 = mHasSpeedScale =
        mHasTimeToArrive = 0;
    mEvent = 2;
    mMode = 0;
    mStartKind = -1;
    mBase = -1;
    mIsLanding = -1;
    mPathPlace = 0.0f;
    mLean = 0.0f;
    mAnimationSpeed = 0.0f;
    mSetOffTime = -1.0f;
    mTimeLimit = -1.0f;
    mLowestSpeed = -1.0f;
    mTopSpeed = -1.0f;
    mStrideLength = 0.0f;
    mStrideStretch = 1.0f;
    mAlternateMovement = mSuppressAlternateMovement = 0;
    mExtraModes = 0;
    mBarredModes = 0;
    mAlternateCount = 0;
    mAlternatePoint = gZeroCoord3;
    mAlternateDirection = gZeroCoord3;
    mAlternateAllowance = 5;
    mAlternateSetup = 2;
    mHasAlternateDirection = mUnkFlag11 = 0;
    mRunnerToTag = 0;
    mFlag12 = 0;
}

// Clears the selected movement before evaluating a new request.
void cGoalMovement::ClearResult() {
    mStage = 0;
    mMode = 0;
    mStartKind = kStartNone;
    mExtraModes = 0;
    mBarredModes = 0;
}

// Supplies a destination projected onto the field plane.
cGoalMovement* cGoalMovement::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    return this;
}

// Sets the inner goal's destination to the supplied base.
cGoalMovement* cGoalMovement::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
    return this;
}

// Supplies a direction along the field plane to the animation request.
cGoalMovement* cGoalMovement::SetDirection(COORD3 direction) {
    direction.y = 0.0f;
    cMovementRequest::SetDirection(direction);
    return this;
}

// Has the player be there at a scene time. 0 or less leaves the time to the player.
cGoalMovement* cGoalMovement::SetTimeToArrive(float value) {
    if (value > 0.0f) {
        mTimeToArrive = value;
        mHasTimeToArrive = 1;
    } else {
        mHasTimeToArrive = 0;
    }
    return this;
}

// Sets what the player's running speed is multiplied by.
cGoalMovement* cGoalMovement::SetSpeedScale(float value) {
    mSpeedScale = value;
    mHasSpeedScale = 1;
    return this;
}

// Gives the movement a number of seconds, after which it ends.
cGoalMovement* cGoalMovement::SetTimeLimit(float value) {
    mTimeLimit = value;
    return this;
}

// Whether the player is at the destination: within what the goal allows, or within four feet while
// one of four stops plays.
bool cGoalMovement::IsFinished(cPlayer* player, cChooseTarget* target) {
    if (mStage > 2)
        return false;
    if (mHasTimeToArrive) {
        float now = player->mScene->GetFrameTime();
        if (now < mTimeToArrive)
            return false;
    }
    unsigned int kind = 0;
    COORD3 position = gZeroCoord3;
    GetStart(player, target, &position, 0, 0, 0, &kind, 0);
    switch (kind) {
    case 0x12A7B064:
    case 0x2D9F492A:
    case 0x58A2B20F:
    case 0x67A49CBA:
        return false;
    }
    float distance = FlatLengthSquared(Subtract(GetDestination(), position));
    if ((kind == 0xFA52B1B5 || kind == 0xA84A0C58 || kind == 0x7942CA79 || kind == 0xF90D27A1)
        && distance < 48.0f * 48.0f)
        return true;
    float range = player->GetMovementRange(GetMovementAllowance(), 1);
    return distance < range;
}

// Checks the owning player's animation node against the kind required by this movement test.
bool cGoalMovement::IsTurning() {
    cPlayer* player = GetMovementRequestOwner(this);
    if (player) {
        cAnimationNode* node = player->mNodes618[0];
        if (node && node->mKindId == 0x998C3D11) {
            return true;
        }
    }
    return false;
}

// How the curved path to the destination leaves the player: straight at the destination, or the way
// they face in the two animations that turn on the spot.
COORD3 cGoalMovement::GetStartTangent(cPlayer* player, cChooseTarget* target, float speed) {
    COORD3 position;
    float heading;
    GetStart(player, target, &position, &heading, 0, 0, 0, 0);
    COORD3 way = Subtract(GetMovementDestination(), position);
    if (!IsAnimationCode9Or11(player, 0))
        heading = GetHeading(way);
    float distance = Length(way);
    COORD3 tangent = MakeTangent(heading, speed, distance);
    return tangent;
}

// How that path comes in at the destination.
COORD3 cGoalMovement::GetEndTangent(cPlayer* player, cChooseTarget* target, float speed) {
    COORD3 position;
    GetStart(player, target, &position, 0, 0, 0, 0, 0);
    float heading = GetEndHeading(player, target);
    COORD3 destination = GetMovementDestination();
    float distance = Length(Subtract(destination, position));
    COORD3 tangent = MakeTangent(heading, speed, distance);
    return tangent;
}

// The heading the way ends in: the direction asked for, else half way round to where the player's next
// action takes them, else straight on.
float cGoalMovement::GetEndHeading(cPlayer* player, cChooseTarget* target) {
    float result = 0.0f;
    if (HasMovementDirection() && (mAlternateMovement || mGoal->mAction->mKind != 10)) {
        result = GetHeading(GetMovementDirection());
    } else {
        COORD3 position;
        float heading;
        GetStart(player, target, &position, &heading, 0, 0, 0, 0);
        COORD3 way = Subtract(GetMovementDestination(), position);
        cPlayerAction* next = mAction->GetNext();
        if (next && next->GetGoal()->mHasDestination) {
            COORD3 nextWay = Subtract(next->GetGoal()->GetDestination(), GetMovementDestination());
            float nextHeading = GetHeading(nextWay);
            float wayHeading = GetHeading(way);
            float turn = AngleBetween(nextHeading, wayHeading);
            result = turn * 0.5f + wayHeading;
        } else {
            result = GetHeading(way);
        }
    }
    return result;
}

// A curve's direction at one end. It pulls the harder the faster the player is and, below 90 feet,
// the farther there is to go.
COORD3 cGoalMovement::MakeTangent(float heading, float speed, float distance) {
    COORD3 tangent = Scale(HeadingDirection(heading), speed * 3.0f);
    float part = distance / (90.0f * 12.0f);
    part = CLAMP(part, 0.001f, 1.0f);
    ScaleBy(tangent, part);
    return tangent;
}

// Picks how to move from how far there is to go: stand, a turn, a step, a jog or a run.
int cGoalMovement::ChooseMode(cPlayer* player, cChooseTarget* target) {
    int mode = 0;
    COORD3 position = gZeroCoord3;
    unsigned int kind = 0;
    GetStart(player, target, &position, 0, 0, 0, &kind, 0);
    COORD3 way = Subtract(GetMovementDestination(), position);
    float distance = GroundLengthSquared(way);
    float range = player->GetMovementRange(GetMovementAllowance(), 1);
    if (kind == 0xB4F5C907)
        range = 24.0f * 24.0f;
    bool hurry = true;
    if (!mHasTimeToArrive) {
        float rate = player->GetRunRate(GetMovementSetup());
        // A metre a second over a jog.
        hurry = rate >= player->mFloat724 + 39.37008f;
    }
    bool turned = false;
    if (mHasDirection) {
        float turn = AngleBetween(GetHeading(way), GetHeading(mDirection));
        // The absolute value is taken of the comparison: only a turn to one side counts.
        if (Abs(turn > 3.1415927f / 8.0f))
            turned = true;
    }
    // The modes that suit the distance, and then the ones that suit what the player is doing.
    int near = 0;
    if (distance < range)
        near |= kModeStand;
    if (distance < 42.0f * 42.0f)
        near |= kModeTurn;
    if (distance < 84.0f * 84.0f && hurry)
        near |= kModeStep;
    if (distance < 192.0f * 192.0f && hurry && turned)
        near |= kModeJog;
    near |= kModeRun;
    bool canStand = true;
    bool canTurn = true;
    bool canStep = true;
    bool canJog = true;
    // Never cleared: a player can always run.
    bool canRun = true;
    if (IsAnimationCode9Or11(player, target) || IsAnimationCode24(player, target)
        || IsAnimationCode12(player, target)) {
        canStand = false;
        canTurn = false;
        canStep = false;
    }
    if (kind == 0x2D9F492A)
        canJog = false;
    int can = 0;
    if (canStand)
        can |= kModeStand;
    if (canTurn)
        can |= kModeTurn;
    if (canStep)
        can |= kModeStep;
    if (canJog)
        can |= kModeJog;
    if (canRun)
        can |= kModeRun;
    int modes = near & can;
    modes &= ~mBarredModes;
    modes |= mExtraModes;
    if (!modes)
        modes = near & can;
    if (modes & kModeStand)
        mode = kModeStand;
    else if (modes & kModeTurn)
        mode = kModeTurn;
    else if (modes & kModeStep)
        mode = kModeStep;
    else if (modes & kModeJog)
        mode = kModeJog;
    else
        mode = IsRunner(player) ? kModeBaseRun : kModeRun;
    return mode;
}

// What the player is to play before the move, as an eStartKind.
int cGoalMovement::GetStartKind(int mode, cPlayer* player, cChooseTarget* target) {
    int result = kStartNone;
    COORD3 position;
    float heading;
    unsigned int kind = 0;
    GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
    switch (mode) {
    case kModeStand:
        result = kStartNone;
        break;
    case kModeTurn:
        result = kStartNone;
        break;
    case kModeStep:
        if (!HasMovementDirection()) {
            COORD3 position;
            float heading;
            GetStart(player, target, &position, &heading, 0, 0, 0, 0);
            float wayHeading = GetHeading(Subtract(GetMovementDestination(), position));
            float turn = AngleBetween(heading, wayHeading);
            if (Abs(turn) > 22.5f * (3.141593f / 180.0f))
                result = kStartFace;
        }
        break;
    case kModeJog:
    case kModeRun:
    case kModeBaseRun: {
        int shortStep = 0;
        int isClose = 0;
        COORD3 point = GetMovementDestination();
        cCatchGoal* goal = mGoal->mAction->GetCatch();
        if (goal && goal->mHasDestination)
            point = goal->GetCatchPoint();
        float limit = GetTurnLimit(player);
        if (ShouldFinishTurn(player, 0, GetMovementDestination(), point, 0, 0, &shortStep, limit,
                             &isClose)) {
            if (isClose)
                result = kStartStop;
            else if (shortStep)
                result = kStartShortTurn;
            else if (GetMovementSetup() <= kPaceJog || mStartPace <= kPaceJog)
                result = kStartStop;
            else
                result = kStartTurn;
        }
        break;
    }
    default:
        result = kStartNone;
        break;
    }
    return result;
}

// Picks how to move, and again from where the animations of that mode would leave the player.
int cGoalMovement::PlanMode(cPlayer* player) {
    int mode = ChooseMode(player, 0);
    unsigned int animations[6];
    int count = GetCandidateAnimationIds(mode, animations);
    if (count > 0) {
        cChooseTarget start(player);

        cChooseTarget plan;
        cChooseTarget end;
        float shortest = 99999.9f;
        player->mChooserValues.UsePlan();
        player->SetPlayRate(-1.0f);
        player->SetValue03(2);
        float heading = GetHeading(Subtract(GetMovementDestination(), player->GetGroundPosition()));
        player->mChooserValues.SetInUse(kValue43, 0);
        player->SetValue02(heading);
        player->mChooserValues.SetValue(kValueDiveDirection, heading);
        unsigned int animation = 0;
        for (int i = 0; i < count; i++) {
            plan.Set(&start);
            float time = 0.0f;
            player->mNodes618[0]->PlayAhead(&plan, animations[i], gLeaveCurrentEvent, &time, 0);
            if (time < shortest) {
                shortest = time;
                animation = animations[i];
            }
        }
        if (shortest > 0.0f) {
            end.Set(&start);
            float time = 0.0f;
            player->mNodes618[0]->PlayAhead(&end, animation, gLeaveCurrentEvent, &time,
                                              cAnimationNode::kMoveState | cAnimationNode::kAdjust);
        }
        player->mChooserValues.Restore();
        if (shortest > 0.0f) {
            plan.Set(&start);
            plan.mTransform = end.mTransform;
            plan.mFlags |= cAnimationState::kHasTransform;
            int allowance = mAllowance;
            int least = 5;
            if (allowance <= 5)
                least = allowance;
            mAllowance = least;
            mode = ChooseMode(player, &plan);
            mAllowance = allowance;
        }
    }
    return mode;
}

// Stops a player who has only just started to run and would come out of the start facing the wrong way.
int cGoalMovement::StopWrongStart(cPlayer* player) {
    float latest = 0.25f;
    cAnimationNode* node = player->mNodes618[0];
    unsigned int next = node->mUnk83C;
    unsigned int animation = 0;
    bool found;
    switch (node->mKindId) {
    case 0x3453C76B:
    case 0xA713FF5B:
        found = true;
        animation = IsRunner(player) ? 0x0E42832C : 0xEA68D008;
        break;
    case 0xECC40882:
        found = true;
        animation = 0x8BE34829;
        break;
    default:
        found = false;
        break;
    }
    if (found && (next == 0x2D9F492A || next == 0x67A49CBA)
        && node->GetAnimationTime(0) < latest) {
        cChooseTarget target(player);
        float time = 0.0f;
        node->PlayAhead(&target, next, gLeaveCurrentEvent, &time, 0, 0, 0, cAnimationNode::kMoveState);
        float heading = target.GetAngle();
        float wayHeading = HeadingTo(player->GetGroundPosition(), GetMovementDestination());
        float turn = AngleBetween(wayHeading, heading);
        if (Abs(turn) > 3.1415927f / 8.0f) {
            node->StartState(animation, 0.0f, 0);
            mStage = 0;
            return 1;
        }
    }
    return 0;
}

// Stops a player whose stop would end more than five feet from the destination.
int cGoalMovement::StopNearEnd(cPlayer* player) {
    if (mStartPace > kPaceRun || GetMovementSetup() == kPaceAllOut) {
        if (mGoal->mAction->GetMoveGoal()) {
            float earliest = 0.4f;
            cAnimationNode* node = player->mNodes618[0];
            unsigned int kind = node->mKindId;
            if ((kind == 0x7133B4CB || kind == 0xC96D745B)
                && node->GetAnimationTime(0) > earliest) {
                cChooseTarget target(player);
                float time = 0.0f;
                node->PlayAhead(&target, kind, gEndEvent, &time, 0, 0, 0, cAnimationNode::kMoveState);
                COORD3 position = target.GetPoint();
                float distance = FlatDistanceSquared(position, GetMovementDestination());
                if (distance > 60.0f * 60.0f) {
                    node->StartState(0xEA68D008, 0.0f, 0);
                    mStage = 0;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Evaluates the inner movement request against the current player.
int cGoalMovement::Update(cPlayer* player) {
    return SelectMovementForPlayer(player);
}

// Moves the player along for one frame. Returns 1 while the movement goes on; otherwise gives up the
// detour round a teammate, or the movement itself once that is done.
int cGoalMovement::SelectMovementForPlayer(cPlayer* player) {
    cTPScene* scene = player->mScene;
    float now = scene->GetFrameTime();
    RaiseStage(1);
    if (mStage <= 1) {
        mStartTime = now;
        if (mGoal->mAction->GetCatch())
            mUnkFlag17 = 1;
        if (IsRunner(player) && mGoal->mAction->GetMoveGoal())
            mAllowance = 11;
        if (IsAnimationCode5(player, 0) && mPace == kPaceWalk)
            mStartKind = kStartStop;
    }
    if (mStage <= 1) {
        cBallActor* ball = scene->mBall;
        if (ball) {
            if (IsAnimationCode24(player, 0) && player != ball->mAttachedPlayer)
                mStartKind = kStartRunOn;
            if (mGoal->mAction->GetMoveGoal() && player->mNodes618[0]->mKindId == 0x193EE819) {
                int base = player->GetNearestBase(0);
                if (FlatDistanceSquared(GetMovementDestination(), kBasePositions[base])
                    < 36.0f * 36.0f)
                    mStartKind = kStartStopAtBase;
            }
        }
    }
    int early = PlayStart(player);
    if (early != -1)
        return early;
    AvoidTeammate(player, scene);
    if (player->mHeldOffWall
        && FlatDistanceSquared(player->mPosition, GetDestination()) < 60.0f * 60.0f)
        return ClearAlternateMovement();
    if (mMode == 0) {
        mMode = PlanMode(player);
        if ((mMode == kModeRun || mMode == kModeJog) && mGoal->mAction->GetCatch())
            mAllowance = 4;
    }
    if (mMode == kModeBaseRun)
        mLowestSpeed = player->mFloat724;
    if (mMode == kModeNone)
        return ClearAlternateMovementForSelection();
    if (mStage <= 1) {
        if (mMode == kModeTurn && !HasMovementDirection())
            SetDirection(Subtract(GetMovementDestination(), player->GetGroundPosition()));
        if ((mMode == kModeStand || mMode == kModeTurn || mMode == kModeStep) && mUnkFlag11)
            SetDirection(mFinalDirection);
    }
    if (mStage <= 1) {
        SetStartTime(player);
        if (now < mSetOffTime) {
            if (!IsAnimationCode3_4_7Or16(player, 0))
                SetFallbackMovementAnimation(player);
            return 1;
        }
    }
    if (mStage > 1 && mTimeLimit > 0.0f && now - mStartTime > mTimeLimit)
        return ClearAlternateMovement();
    if (TagRunner(player, mRunnerToTag))
        return 3;
    if (mStage > 4) {
        if (mUnkFlag15) {
            if (TurnAtEnd(player))
                return ClearAlternateMovementForSelection();
            return 1;
        }
        return ClearAlternateMovement();
    }
    int result = 1;
    switch (mMode) {
    case kModeStand:
        result = SelectMovementForCurrentAnimation(player);
        break;
    case kModeTurn:
        result = UpdateTurn(player);
        break;
    case kModeStep:
        result = UpdateStep(player);
        break;
    case kModeJog:
        result = UpdateJog(player);
        break;
    case kModeRun:
        result = UpdateRun(player);
        break;
    case kModeBaseRun:
        result = UpdateBaseRun(player);
        break;
    case kModeFacing:
        result = UpdateMode64(player);
        break;
    case kModeNone: // has returned above
        result = 2;
        break;
    }
    RaiseStage(2);
    switch (result) {
    case 0:
        return ClearAlternateMovement();
    case 2:
        return ClearAlternateMovementForSelection();
    }
    return result;
}

// Works out when a fielder who is to arrive at a set time must start to move, from a plan of the way
// at a middling speed.
void cGoalMovement::SetStartTime(cPlayer* player) {
    if (mSetOffTime > 0.0f)
        return;
    if (mSetOffTime == 0.0f
        && (IsAnimationCode3_4_7Or16(player, 0) || IsAnimationCode20(player, 0)
            || IsAnimationCode28(player, 0))) {
        float now = player->mScene->GetFrameTime();
        float speed = mLowestSpeed;
        mLowestSpeed = (player->mFloat728 + player->mFloat724) * 0.5f;
        cChooseTarget target(player);
        SelectMovement(player, &target, 1, -1.0f, 0, 0, 0);
        mLowestSpeed = speed;
        float needed = target.mPlanTime;
        float left = mTimeToArrive - now;
        float spare = left - needed;
        mSetOffTime = now + spare;
    }
}

// Keeps a fallback animation for active transition codes, or tries a new movement selection.
int cGoalMovement::SelectMovementForCurrentAnimation(cPlayer* player) {
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0) &&
        !IsAnimationCode20To27(player, 0)) {
        if (TurnAtEnd(player))
            return 2;
    } else {
        SetFallbackMovementAnimation(player);
    }
    return 1;
}

// Turns the player, or takes the step or two to the point, in the animation of mode 2. What the
// animation is still short of the point and of the way to face is shared over its frames.
int cGoalMovement::UpdateTurn(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    float now = GetMovementRequestScene(this)->GetFrameTime();
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
    float range = player->GetMovementRange(GetMovementAllowance(), 1);
    float distance = FlatDistanceSquared(position, GetMovementDestination());
    float directionHeading = GetHeading(GetMovementDirection());
    float wayHeading = GetHeadingAfterStep(position, GetMovementDestination(), heading, 0.0f);
    float facing = wayHeading;
    if (HasMovementDirection())
        facing = GetHeading(GetMovementDirection());
    if (kind == 0x58A2B20F) {
        float part = node->GetAnimationTime(0);
        if (part > 0.9f) {
            if (distance < range) {
                RaiseStage(5);
                return 2;
            }
            SetFallbackMovementAnimation(player);
            mStage = 0;
            return 1;
        }
    }
    if (mStage <= 2) {
        bool isNear = distance < 12.0f * 12.0f;
        bool isTurned = false;
        float turn = 0.0f;
        if (isNear && HasMovementDirection()) {
            turn = AngleBetween(heading, directionHeading);
            isTurned = Abs(turn) < 15.0f * (3.141593f / 180.0f);
        }
        if (isNear && isTurned) {
            if (distance > range) {
                // Close enough to be moved over a third of what is left each frame.
                SetFallbackMovementAnimation(player);
                player->SetPosition(Subtract(
                    position, Scale(Subtract(position, GetMovementDestination()), 0.333f)));
                player->SetWrappedHeading(heading - turn * 0.333f);
                return 1;
            }
            return 0;
        }
        player->mChooserValues.SetValue(kValueStepDirection, wayHeading);
        player->mChooserValues.SetValue(kValueStepFacing, facing);
        if (GetMovementSetup() <= kPaceRun || mStartPace == kPaceJog)
            player->mChooserValues.SetValue(kValue09, -1.0f);
        else
            player->mChooserValues.SetValue(kValue09, 2.0f);
    }
    if (mStage <= 1) {
        player->TurnBy(0.0f, 0);
        player->ShiftBy(gZeroCoord3, 1.0f, 1.0f, 0);
    }
    node->SetState(0x58A2B20F, false, 0);
    if (node->mKindId != 0x58A2B20F)
        return 1;
    if (gFitTurnAlways || (node->GetPreviousAnimationKind() == 0 && mStage <= 3)) {
        float time;
        COORD3 end;
        COORD3 endAngles;
        cChooseTarget target(player);
        int answer = node->PlayAhead(&target, 0x58A2B20F, gEndEvent, &time, &end, &endAngles, 0,
                                     cAnimationNode::kMoveState);
        if (answer & cAnimationNode::kReached) {
            if (mHasTimeToArrive) {
                float rate = gMaxTurnRate;
                float left = mTimeToArrive - now;
                if (left > 0.0f) {
                    rate = time / (mTimeToArrive - now);
                    rate = CLAMP(rate, 1.0f, gMaxTurnRate);
                }
                player->mChooserValues.SetValue(kValue09, rate);
            }
            int frames = (int)(float)floor(time * 60.0f / gFrameStep + 0.5f);
            if (frames > 0) {
                float turn = AngleBetween(facing, endAngles.y);
                player->TurnBy(turn / frames, frames);
                COORD3 shift = Subtract(GetDestination(), end);
                shift.y = 0.0f;
                COORD3 wanted = Subtract(GetDestination(), position);
                COORD3 planned = Subtract(end, position);
                float stretchX = 1.0f;
                float stretchZ = 1.0f;
                if (Abs(planned.x) > 12.0f) {
                    shift.x = 0.0f;
                    stretchX = wanted.x / planned.x;
                }
                if (Abs(planned.z) > 12.0f) {
                    shift.z = 0.0f;
                    stretchZ = wanted.z / planned.z;
                }
                player->ShiftBy(Divide(shift, frames), stretchX, stretchZ, frames);
            }
        }
    }
    if (node->GetPreviousAnimationKind() == 0)
        RaiseStage(4);
    else
        RaiseStage(3);
    return 1;
}

// Takes the short step of mode 4, at a speed that fits the animation's own.
int cGoalMovement::UpdateStep(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
    float range = player->GetMovementRange(GetMovementAllowance(), 0);
    COORD3 way = Subtract(GetMovementDestination(), position);
    float distance = Length(way);
    float wayHeading = GetHeading(way);
    float finalHeading = GetFinalHeading(player, 0, wayHeading);
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0)
        && !IsAnimationCode20To27(player, 0) && distance < range) {
        if (TurnAtEnd(player))
            return 2;
        return 1;
    }
    if (mStage <= 3) {
        int start = GetStartKind(mMode, player, 0);
        if (start == kStartFace) {
            mStartKind = kStartFace;
            return 1;
        }
        float speed = LimitSpeed(player, -1.0f, 0);
        player->mChooserValues.SetInUse(kValue03, GetGait(player, speed));
    }
    unsigned int animation = GetAnimationForMode(mMode, kind);
    node->SetState(animation, false, 0);
    kind = node->mKindId;
    if (kind != animation)
        return 1;
    if (mStage <= 3) {
        float turn = AngleBetween(finalHeading, wayHeading);
        player->mChooserValues.SetValue(kValueStrafeDirection, turn);
        float time = 0.0f;
        COORD3 end = gZeroCoord3;
        MeasureFromPlayer(player, animation, gEndEvent, &time, &end, 0, 0);
        COORD3 step = Subtract(end, position);
        step.y = 0.0f;
        mAnimationSpeed = Length(step) / time;
    }
    player->mChooserValues.SetValue(kValue09, -1.0f);
    float speed = LimitSpeed(player, -1.0f, 0);
    player->mChooserValues.SetValue(kValue01, speed);
    float rate = speed / mAnimationSpeed;
    rate = CLAMP(rate, 1.0f, 1.2f);
    player->mChooserValues.SetValue(kValue10, rate);
    if (distance >= range)
        player->mChooserValues.SetValue(kValue34, wayHeading);
    player->SetWrappedHeading(finalHeading);
    player->mChooserValues.SetValue(kValue00, 0.0f);
    RaiseStage(4);
    return 1;
}

// Moves the player at a jog, mode 8, turned to the way there.
int cGoalMovement::UpdateJog(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    if (mStage <= 2) {
        // Not used for anything.
        unsigned int previous = node->GetPreviousAnimationKind();
    }
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
    float range = player->GetMovementRange(GetMovementAllowance(), 0);
    COORD3 way = Subtract(GetMovementDestination(), position);
    float distance = Length(way);
    float wayHeading = GetHeading(way);
    float finalHeading = GetFinalHeading(player, 0, wayHeading);
    float wantedSpeed = GetMovementSpeed(player, 0);
    float speed = LimitSpeed(player, wantedSpeed, 0);
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0)
        && !IsAnimationCode20To27(player, 0) && distance < range) {
        if (TurnAtEnd(player))
            return 2;
        return 1;
    }
    if (mStage <= 1 && StopWrongStart(player))
        return 1;
    if (mStage <= 2) {
        int start = GetStartKind(mMode, player, 0);
        if (start == kStartShortTurn) {
            mStartKind = kStartShortTurn;
            return 1;
        }
    }
    if (StopNearEnd(player))
        return 1;
    unsigned int animation = GetAnimationForMode(mMode, kind);
    float startRate = -1.0f;
    if (mStage <= 2) {
        float startHeading = GetHeadingToDestination(player, 0);
        float endHeading = GetFinalHeading(player, 0, wayHeading);
        startRate = SetRunValues(player, heading, startHeading, endHeading, wayHeading, speed,
                                 wantedSpeed);
        int blend = mFlag12 ? 3 : 2;
        player->mChooserValues.SetInUse(kValue13, blend);
    }
    node->SetState(animation, false, 0);
    kind = node->mKindId;
    if (kind != animation) {
        if (kind == 0xECC40882 || kind == 0x858075AA || kind == 0x3453C76B || kind == 0x44D39191
            || kind == 0xA713FF5B || kind == 0xCA0C5FC1) {
            if (mStage <= 2)
                player->mChooserValues.SetValue(kValue09, startRate);
            RaiseStage(3);
        }
        return 1;
    }
    mStartKind = kStartNone;
    if (mStage <= 3) {
        mStartKind = GetStartKind(mMode, player, 0);
        if (mStartKind == kStartTurn || mStartKind == kStartStop) {
            mStage = 0;
            return 1;
        }
    }
    if (mStage <= 3) {
        float turn = AngleBetween(finalHeading, wayHeading);
        player->mChooserValues.SetValue(kValueMedDistDirection, turn);
        float time = 0.0f;
        COORD3 end;
        MeasureFromStart(player, animation, gEndEvent, &time, &end, 0, 0);
        mAnimationSpeed = FlatLength(end) / time;
    }
    float rate = speed / mAnimationSpeed;
    player->mChooserValues.SetValue(kValue09, rate);
    player->mChooserValues.SetValue(kValue01, speed);
    player->SetWrappedHeading(wayHeading);
    player->mChooserValues.SetValue(kValue00, 0.0f);
    RaiseStage(4);
    return 1;
}

// Runs the player to the destination, mode 16. From three feet out they turn to it a part at a time,
// the more the nearer they are.
int cGoalMovement::UpdateRun(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    if (mStage <= 2) {
        // Not used for anything.
        unsigned int previous = node->GetPreviousAnimationKind();
    }
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
    float range = player->GetMovementRange(GetMovementAllowance(), 0);
    float wantedSpeed = GetMovementSpeed(player, 0);
    float speed = LimitSpeed(player, wantedSpeed, 0);
    COORD3 way = Subtract(GetMovementDestination(), position);
    float distance = Length(way);
    float wayHeading = GetHeading(way);
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0)
        && !IsAnimationCode20To27(player, 0) && distance < range) {
        if (TurnAtEnd(player))
            return 2;
        return 1;
    }
    if (mStage <= 1 && StopWrongStart(player))
        return 1;
    if (mStage <= 2) {
        int start = GetStartKind(mMode, player, 0);
        if (start == kStartShortTurn) {
            mStartKind = kStartShortTurn;
            return 1;
        }
    }
    if (StopNearEnd(player))
        return 1;
    unsigned int animation = GetAnimationForMode(mMode, kind);
    float startRate = -1.0f;
    if (mStage <= 2) {
        float startHeading = GetHeadingToDestination(player, 0);
        float endHeading = GetFinalHeading(player, 0, wayHeading);
        startRate = SetRunValues(player, heading, startHeading, endHeading, wayHeading, speed,
                                 wantedSpeed);
        player->mChooserValues.SetValue(kValue10, -1.0f);
        player->mChooserValues.SetValue(kValue34, startHeading);
    }
    node->SetState(animation, false, 0);
    kind = node->mKindId;
    if (kind != animation) {
        if (kind == 0xECC40882 || kind == 0x858075AA || kind == 0x3453C76B || kind == 0x44D39191
            || kind == 0xA713FF5B || kind == 0xCA0C5FC1) {
            if (mStage <= 2)
                player->mChooserValues.SetValue(kValue09, startRate);
            RaiseStage(3);
        }
        if (IsAnimationCode24(player, 0) && mGoal->mAction->GetMoveGoal() && kind == 0x5B23BCCF) {
            float turn = AngleBetween(wayHeading, heading);
            // The absolute value is taken of the comparison: any turn to the other side passes.
            if (Abs(turn < 3.1415927f / 4.0f)) {
                wayHeading = turn * 0.2f + heading;
                player->SetWrappedHeading(wayHeading);
            }
        }
        return 1;
    }
    mStartKind = kStartNone;
    if (mStage <= 3) {
        mStartKind = GetStartKind(mMode, player, 0);
        if (mStartKind == kStartTurn || mStartKind == kStartStop) {
            mStage = 0;
            return 1;
        }
    }
    player->mChooserValues.SetValue(kValue00, 0.0f);
    player->mChooserValues.SetValue(kValue09, -1.0f);
    player->mChooserValues.SetValue(kValue01, speed);
    if (distance > 36.0f) {
        float left = (distance - 36.0f) / 60.0f;
        float part = 0.2f / left;
        part = CLAMP(part, 0.2f, 1.0f);
        wayHeading = part * AngleBetween(wayHeading, heading) + heading;
    }
    player->SetWrappedHeading(wayHeading);
    RaiseStage(4);
    return 1;
}

// Runs the movement evaluation used when the selected request mode is 64.
int cGoalMovement::UpdateMode64(cPlayer* player) {
    return EvaluateMode64(player);
}

// Moves the player in mode 64, facing another way than they go.
int cGoalMovement::EvaluateMode64(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    if (mStage <= 2) {
        // Not used for anything.
        unsigned int previous = node->GetPreviousAnimationKind();
    }
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
    float range = player->GetMovementRange(GetMovementAllowance(), 0);
    float speed = LimitSpeed(player, -1.0f, 0);
    COORD3 way = Subtract(GetMovementDestination(), position);
    float distance = Length(way);
    float wayHeading = GetHeading(way);
    float finalHeading = GetFinalHeading(player, 0, wayHeading);
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0)
        && !IsAnimationCode20To27(player, 0) && distance < range) {
        if (TurnAtEnd(player))
            return 2;
        return 1;
    }
    if (mStage <= 1) {
        if (StopWrongStart(player))
            return 1;
        int start = GetStartKind(mMode, player, 0);
        if (start == kStartShortTurn) {
            mStartKind = kStartShortTurn;
            return 1;
        }
    }
    if (StopNearEnd(player))
        return 1;
    unsigned int animation = GetAnimationForMode(mMode, kind);
    float startRate = -1.0f;
    if (mStage <= 2) {
        float startHeading = GetHeadingToDestination(player, 0);
        startRate = SetRunValues(player, heading, startHeading, finalHeading, wayHeading, speed,
                                 -1.0f);
    }
    node->SetState(animation, false, 0);
    kind = node->mKindId;
    if (kind != animation) {
        if (kind == 0xECC40882 || kind == 0x858075AA || kind == 0x3453C76B
            || kind == 0x44D39191 || kind == 0xA713FF5B || kind == 0xCA0C5FC1) {
            if (mStage <= 2)
                player->mChooserValues.SetValue(kValue09, startRate);
            RaiseStage(3);
        } else if (kind == 0x193EE819) {
            player->mChooserValues.SetValue(kValue09, -1.0f);
        }
        return 1;
    }
    mStartKind = kStartNone;
    if (mStage <= 3) {
        mStartKind = GetStartKind(mMode, player, 0);
        if (mStartKind == kStartTurn || mStartKind == kStartStop) {
            mStage = 0;
            return 1;
        }
    }
    if (mStage <= 3 || mAnimationSpeed == 0.0f) {
        float time = 0.0f;
        COORD3 end;
        MeasureFromStart(player, animation, gEndEvent, &time, &end, 0, 0);
        end.y = 0.0f;
        mAnimationSpeed = Length(end) / time;
    }
    float rate = speed / mAnimationSpeed;
    player->mChooserValues.SetValue(kValue09, rate);
    player->mChooserValues.SetValue(kValue01, speed);
    player->SetWrappedHeading(wayHeading);
    player->mChooserValues.SetValue(kValue00, 0.0f);
    mStage = 4;
    return 1;
}

// Turns the player on the spot: to the way asked for or, before a step (kStartFace), to the way
// there. What the animation is short of the turn is shared over its frames.
void cGoalMovement::TurnToFace(cPlayer* player) {
    float heading = player->mNodes618[0]->GetHeading();
    cAnimationNode* node = player->mNodes618[0];
    COORD3 position = player->GetGroundPosition();
    float facing = 0.0f;
    if (mStartKind == kStartFace) {
        float wayHeading = GetHeading(Subtract(GetMovementDestination(), position));
        facing = wayHeading;
        if (node->mKindId == 0xB4F5C907) {
            float turn = AngleBetween(facing, heading);
            // The absolute value is taken of the comparison: any turn to the other side passes.
            if (Abs(turn < 22.5f * (3.141593f / 180.0f))) {
                mStartKind = kStartNone;
                return;
            }
        }
    } else {
        if (!HasMovementDirection()) {
            mStartKind = kStartNone;
            return;
        }
        facing = GetHeading(GetMovementDirection());
    }
    if (mStage <= 1)
        player->TurnBy(0.0f, 0);
    float turn = AngleBetween(heading, facing);
    if (!mUnkFlag14 && Abs(turn) < 15.0f * (3.141593f / 180.0f)) {
        SetFallbackMovementAnimation(player);
        player->SetWrappedHeading(heading - turn * 0.333f);
        return;
    }
    if (node->mKindId == 0xB4F5C907 && node->GetAnimationTime(0) >= 0.99f) {
        mUnkFlag14 = 0;
        SetFallbackMovementAnimation(player);
        mStartKind = kStartNone;
        return;
    }
    if (!mUnkFlag14) {
        player->mChooserValues.SetValue(kValue16, turn);
        if (GetMovementSetup() <= kPaceRun || mStartPace == kPaceJog)
            player->mChooserValues.SetValue(kValue17, 0.0f);
        else
            player->mChooserValues.SetValue(kValue17, 1.0f);
        if (GetMovementSetup() != kPaceWalk && GetMovementSetup() != kPaceJog
            && player->mScene->mBall->mAttachedPlayer == player)
            player->mChooserValues.SetInUse(kValue15, 1);
        else
            player->mChooserValues.SetInUse(kValue15, 0);
    }
    player->ClearPos948();
    if (IsRunner(player)) {
        float distance = 0.0f;
        int base = player->GetNearestBase(&distance);
        if (distance < 24.0f * 24.0f)
            player->SetPos948(kBasePositions[base]);
    }
    node->SetState(0xB4F5C907, false, 0);
    if (node->mKindId == 0xB4F5C907 && !mUnkFlag14 && node->GetPreviousAnimationKind() == 0) {
        mUnkFlag14 = 1;
        cChooseTarget target(player);
        float time;
        COORD3 endAngles;
        int answer = node->PlayAhead(&target, 0xB4F5C907, gEndEvent, &time, 0, &endAngles, 0,
                                     cAnimationNode::kMoveState);
        if (answer & cAnimationNode::kReached) {
            if (mHasTimeToArrive) {
                float now = player->mScene->GetFrameTime();
                float rate = gMaxFaceRate;
                float left = mTimeToArrive - now;
                if (left > 0.0f) {
                    rate = time / (mTimeToArrive - now);
                    rate = CLAMP(rate, 1.0f, gMaxFaceRate);
                }
                player->mChooserValues.SetValue(kValue09, rate);
            } else if (GetMovementSetup() == kPaceAllOut) {
                player->mChooserValues.SetValue(kValue09, 2.5f);
            } else if (GetMovementSetup() == kPaceSprint) {
                player->mChooserValues.SetValue(kValue09, 1.5f);
            } else {
                player->mChooserValues.SetValue(kValue09, -1.0f);
            }
            int frames = (int)(float)floor(time * 60.0f / gFrameStep + 0.5f);
            if (frames > 0) {
                float rest = AngleBetween(facing, endAngles.y);
                player->TurnBy(rest / frames, frames);
            }
        }
    }
}

// Runs the player along a curve that leaves the place they are at and meets the destination the ways
// they are to face at each end: mode 32, for runners. One sent off the field (mFlag13) goes round
// the infield, not across it. Their strides are stretched to fit what is left of the path.
int cGoalMovement::UpdateBaseRun(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    if (mStage <= 2) {
        // Not used for anything.
        unsigned int previous = node->GetPreviousAnimationKind();
    }
    cTPScene* scene = player->mScene;
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
    unsigned int animation = GetAnimationForMode(mMode, kind);
    float speed = LimitSpeed(player, -1.0f, 0);
    float startSpeed = speed;
    if (mFlag13 && player->GetTargetBase() <= BASE_THIRD && !mAlternateMovement
        && !mSuppressAlternateMovement) {
        float offset = 10.0f * 12.0f;
        if (mAlternateCount == 0) {
            if (position.x < 60.0f && position.z < 60.0f) {
                COORD3 facing = HeadingDirection(heading);
                if (CrossProduct(Subtract(GetDestination(), position), facing).y > 0.0f) {
                    mAlternatePoint.x = -offset;
                    mAlternatePoint.y = 0.0f;
                    mAlternatePoint.z = 0.0f;
                    mAlternateDirection.x = -1.0f;
                    mAlternateDirection.y = 0.0f;
                    mAlternateDirection.z = -1.0f;
                    mHasAlternateDirection = 1;
                    mAlternateSetup = 1;
                    mAlternateMovement = 1;
                } else {
                    mSuppressAlternateMovement = 1;
                }
            } else {
                if (position.x > position.z) {
                    if (position.z > 60.0f) {
                        mAlternatePoint.x = offset + 1080.0f;
                        mAlternatePoint.y = 0.0f;
                        mAlternatePoint.z = -offset;
                        mAlternateDirection.x = 0.0f;
                        mAlternateDirection.y = 0.0f;
                        mAlternateDirection.z = -1.0f;
                        mHasAlternateDirection = 1;
                    } else {
                        mAlternatePoint.x = position.x - 2.0f * offset;
                        mAlternatePoint.y = 0.0f;
                        mAlternatePoint.z = -offset;
                        mAlternateDirection.x = -1.0f;
                        mAlternateDirection.y = 0.0f;
                        mAlternateDirection.z = -1.0f;
                        mHasAlternateDirection = 1;
                    }
                } else {
                    if (position.x > 60.0f) {
                        mAlternatePoint.x = -offset;
                        mAlternatePoint.y = 0.0f;
                        mAlternatePoint.z = 2.0f * offset + 1080.0f;
                        mAlternateDirection.x = -1.0f;
                        mAlternateDirection.y = 0.0f;
                        mAlternateDirection.z = 0.0f;
                        mHasAlternateDirection = 1;
                    } else {
                        mAlternatePoint.x = -offset;
                        mAlternatePoint.y = 0.0f;
                        mAlternatePoint.z = position.z + 2.0f * offset;
                        mAlternateDirection.x = -1.0f;
                        mAlternateDirection.y = 0.0f;
                        mAlternateDirection.z = -1.0f;
                        mHasAlternateDirection = 1;
                    }
                }
                mAlternateSetup = 1;
                mAlternateMovement = 1;
            }
        } else if (mAlternateCount == 1) {
            COORD3 way = Subtract(GetDestination(), position);
            bool crosses = false;
            bool side = false;
            for (int i = 0; i < 4; i++) {
                COORD3 toBase = Subtract(kBasePositions[i], position);
                bool baseSide = CrossProduct(way, toBase).y > 0.0f;
                if (i == 0) {
                    side = baseSide;
                } else if (side != baseSide) {
                    crosses = true;
                    break;
                }
            }
            if (crosses) {
                mAlternatePoint.x = -offset;
                mAlternatePoint.y = 0.0f;
                mAlternatePoint.z = -offset;
                mHasAlternateDirection = 0;
                mAlternateSetup = 1;
                mAlternateMovement = 1;
            }
        }
    }
    if (kind == animation) {
        startSpeed = player->mChooserValues.Get(kValue01);
        float gain = speed - startSpeed;
        if (gain != 0.0f) {
            if (gain > 10.0f)
                speed = startSpeed + 1.0f;
            else if (gain < -10.0f)
                speed = startSpeed - 1.0f;
            else
                speed = gain * 0.05f + startSpeed;
        }
    }
    if (mStage <= 1) {
        if (StopWrongStart(player))
            return 1;
        int start = GetStartKind(mMode, player, 0);
        if (start == kStartShortTurn) {
            mStartKind = kStartShortTurn;
            return 1;
        }
    }
    float startRate = -1.0f;
    if (mStage <= 2) {
        float wayHeading = GetHeading(Subtract(GetMovementDestination(), position));
        float startHeading = GetHeadingToDestination(player, 0);
        float endHeading = GetFinalHeading(player, 0, wayHeading);
        startRate = SetRunValues(player, heading, startHeading, endHeading, wayHeading, speed,
                                 -1.0f);
        if (kind == 0xB6129A0D && scene->mUnk700) {
            float delay = scene->mUnk700->mRunnerAI->GetRunDelay(player);
            float time = 0.0f;
            cAnimationState state;
            state.mFlags = 0;
            node->PlayAhead(&state, animation, gStartEvent, &time, 0);
            if (time > 0.0f) {
                float rate = time / (delay + time);
                rate = CLAMP(rate, 0.33f, 1.0f);
                player->mChooserValues.SetValue(kValue09, rate);
            }
        }
    }
    node->SetState(animation, false, 0);
    kind = node->mKindId;
    if (kind != animation) {
        if (kind == 0xECC40882 || kind == 0x858075AA || kind == 0x3453C76B
            || kind == 0x44D39191 || kind == 0xA713FF5B || kind == 0xCA0C5FC1
            || kind == 0x232076BC) {
            if (mStage <= 2 && kind != 0x858075AA)
                player->mChooserValues.SetValue(kValue09, startRate);
            RaiseStage(3);
            player->mChooserValues.SetValue(kValue00, 0.0f);
        }
        player->mChooserValues.SetValue(kValue01, speed);
        return 1;
    }
    mStartKind = kStartNone;
    if (mStage <= 3) {
        mStartKind = GetStartKind(mMode, player, 0);
        if (mStartKind == kStartTurn || mStartKind == kStartStop) {
            mStage = 0;
            return 1;
        }
    }
    if (mStage <= 3) {
        COORD3 start = GetStartTangent(player, 0, startSpeed);
        COORD3 end = GetEndTangent(player, 0, speed);
        mCurve.Reset(0.05f);
        mCurve.AppendPoint(position, start);
        mCurve.AppendPoint(GetMovementDestination(), end);
        mLean = player->mChooserValues.Get(kValue00);
    }
    bool offField = mFlag13;
    float stretch = 1.0f;
    if (!offField) {
        unsigned int event = player->IsLeftHanded() ? 0xF4D4EC26 : 0x0F29E213;
        cAnimationState state;
        float time = 0.0f;
        unsigned int run = node->mKindId;
        state.mFlags = 0;
        player->mNodes618[0]->PlayAhead(&state, run, event, &time, 0);
        bool landing = time < gStrideFrames / 60.0f;
        bool landed = !landing && mIsLanding == 1;
        if (landed) {
            unsigned int run = node->mKindId;
            cAnimationState start;
            start.mTransform.m = identitymatrix4;
            start.mTime = 0.0f;
            start.mKindId = kind;
            start.mFlags = cAnimationState::kHasTransform | cAnimationState::kHasTime
                         | cAnimationState::kHasKind;
            float strideTime = 0.0f;
            COORD3 end = gZeroCoord3;
            player->mNodes618[0]->PlayAhead(&start, run, gEndEvent, &strideTime, &end, 0, 0,
                                            cAnimationNode::kOwnSpace);
            mStrideLength = end.z;
            float left = mCurve.GetLength(0, mPathPlace);
            int strides = (int)(float)floor(left / mStrideLength + 0.5f);
            if (strides > 0) {
                float length = strides * mStrideLength;
                stretch = left / length;
            }
            mStrideStretch = stretch;
        } else {
            stretch = mStrideStretch;
        }
        mIsLanding = landing;
    }
    player->mChooserValues.SetValue(kValue27, stretch);
    float place = mPathPlace;
    float travel = speed * (gFrameStep / 60.0f);
    if (mPathPlace > 0.0f)
        place = mCurve.FindClosest(position, mPathPlace, travel);
    if (gDrawRunPath) {
        DrawMarker(position, cFloatColor(255, 255, 255, 255), 6.0f);
        mCurve.Draw(scene, cFloatColor(255, 0, 0, 255), mPathPlace, 0.0f);
        mCurve.Draw(scene, cFloatColor(0, 0, 255, 255), place, 0.0f);
    }
    mPathPlace = place;
    int found = 0;
    float next = mCurve.Advance(&found, mPathPlace, travel);
    if (!found) {
        TurnAtEnd(player);
        return 0;
    }
    COORD3 way = mCurve.EvaluateDerivative(next);
    float lean = 0.0f;
    float curvature = mCurve.GetCurvature(1, mPathPlace);
    lean = -GetTurnForCurvature(curvature);
    float eased = (lean - mLean) * 0.05f + mLean;
    player->mChooserValues.SetValue(kValue00, eased);
    mLean = eased;
    player->mChooserValues.SetValue(kValue01, speed);
    player->SetWrappedHeading(GetHeading(way));
    RaiseStage(4);
    mPathPlace = next;
    return 1;
}

// Plays what has to come before the move itself: a turn, a step or a stop, by mStartKind. Returns 1 while
// it plays and -1 once the move can begin.
int cGoalMovement::PlayStart(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    int shortStep = 0;
    unsigned int kind = node->mKindId;
    unsigned int previous = node->GetPreviousAnimationKind();
    switch (mStartKind) {
    case kStartRunOn: {
        unsigned int animation = GetAnimationForMode(kModeRun, 0);
        float speed = player->mFloat728;
        player->mChooserValues.SetValue(kValue01, speed);
        if (kind != animation)
            node->StartState(animation, 20.0f, 0);
        if (previous == 0) {
            mMode = 0;
            mStartKind = kStartNone;
            mStage = 0;
        } else {
            return 1;
        }
        break;
    }
    case kStartStopAtBase:
        if (kind != 0xEA68D008)
            node->StartState(0xEA68D008, 4.0f, 0);
        if (previous == 0) {
            mMode = 0;
            mStartKind = kStartNone;
            mStage = 0;
        } else {
            return 1;
        }
        break;
    case kStartStop:
        if (node->mUnk83C != 0xEA68D008) {
            COORD3 position = gZeroCoord3;
            float heading = 0.0f;
            float speed = 0.0f;
            GetStart(player, 0, &position, &heading, &speed, 0, 0, 0);
            float wayHeading
                = GetHeadingAfterStep(position, GetMovementDestination(), heading, 5.9f * 12.0f);
            float turn = AngleBetween(heading, wayHeading) * 0.5f;
            player->mChooserValues.SetValue(kValue19, turn);
            float stopSpeed = speed;
            if (GetMovementSetup() > kPaceRun)
                stopSpeed = 0.0f;
            player->mChooserValues.SetValue(kValue23, stopSpeed);
        }
        node->SetState(0xEA68D008, false, 0);
        if (kind != 0xEA68D008)
            return 1;
        mStartKind = kStartNone;
        mMode = 0;
        mStage = 0;
        break;
    case kStartShortTurn:
        shortStep = 1;
        if (IsAnimationCode12(player, 0)) {
            float time = node->GetAnimationTime(0);
            if (time < 0.75f)
                return 1;
        }
        if (IsAnimationCode24(player, 0)) {
            float time = 0.0f;
            cAnimationState state;
            state.mFlags = 0;
            node->PlayAhead(&state, 0x88FFB3F9, gStartEvent, &time, 0);
            if (time > 0.0f)
                return 1;
        }
        // The short step is then played as the turn is.
    case kStartTurn:
        if (mStage <= 2 && previous == 0) {
            COORD3 position;
            float heading;
            GetStart(player, 0, &position, &heading, 0, 0, 0, 0);
            float direction = 0.0f;
            GetStepTurn(player->mSlot, position, heading, GetMovementDestination(), shortStep,
                        &direction, 0, 0);
            unsigned int animation = shortStep ? 0x88FFB3F9 : 0x998C3D11;
            if (kind != animation) {
                player->mChooserValues.SetValue(kValue22, direction);
                player->mChooserValues.SetInUse(kValue42, IsRunner(player));
                node->SetState(animation, false, 0);
                return 1;
            }
            RaiseStage(3);
            mStartKind = kStartNone;
        }
        break;
    case kStartFace:
        TurnToFace(player);
        return 1;
    }
    return -1;
}

// Ends the movement by turning the player the way asked for. Returns 1 once there is nothing left to
// turn, and 0 while the turn goes on.
int cGoalMovement::TurnAtEnd(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    unsigned int kind = node->mKindId;
    unsigned int next = node->mUnk83C;
    if (mGoal->mAction->mKind == 4 && (mMode == kModeJog || mMode == kModeRun)) {
        cPlayerAction* nextAction = mAction->GetNext();
        if (nextAction && nextAction->mKind == 2) {
            mHasDirection = 0;
            RaiseStage(5);
            return 1;
        }
    }
    if (kind == 0x16979C09 || kind == 0xEFF17291)
        return 1;
    if (HasMovementDirection()) {
        float heading = player->mNodes618[0]->GetHeading();
        if (IsAnimationCode13To15(player, 0)) {
            cChooseTarget target(player);
            float time = 0.0f;
            node->PlayAhead(&target, kind, gEndEvent, &time, 0, 0, 0, cAnimationNode::kMoveState);
            heading = target.GetAngle();
        }
        float wanted = GetHeading(GetMovementDirection());
        float size = Abs(AngleBetween(heading, wanted));
        const float least = 10.0f * (3.141593f / 180.0f);
        float limit = least;
        cCatchGoal* goal = mGoal->mAction->GetCatch();
        if (goal) {
            // Kept in a second value as well, which nothing reads.
            float allowed;
            limit = allowed = goal->GetCatchMode() == kCatchModeRun
                                || goal->GetCatchMode() == kCatchModeRunIn
                                ? 1.0f * (3.141593f / 180.0f)
                                : 30.0f * (3.141593f / 180.0f);
        }
        if (size > limit) {
            mUnkFlag15 = 1;
            if (kind == 0x2D9F492A || kind == 0x67A49CBA || kind == 0x3453C76B
                || kind == 0x44D39191 || kind == 0xA713FF5B || kind == 0xCA0C5FC1) {
                if (goal) {
                    player->SetWrappedHeading(wanted);
                    float part = node->GetAnimationTime(0);
                    float latest = 0.85f;
                    if (part < latest
                        && (kind == 0x3453C76B || kind == 0x44D39191 || kind == 0xA713FF5B
                            || kind == 0xCA0C5FC1))
                        node->StartState(next, 0.0f, 0);
                    RaiseStage(5);
                    return 1;
                }
                if (size > 3.1415927f / 2.0f) {
                    player->mNodes618[0]->StartState(0xEA68D008, 0.0f, 0);
                    mStage = 0;
                } else {
                    wanted = AngleBetween(wanted, heading) * 0.333f + heading;
                    player->SetWrappedHeading(wanted);
                    RaiseStage(5);
                }
            } else {
                TurnToFace(player);
                RaiseStage(5);
            }
            return 0;
        }
        mUnkFlag15 = 0;
    }
    RaiseStage(5);
    return 1;
}

// Uses the requested run-speed scale when present, otherwise calculates the movement speed.
float cGoalMovement::GetMovementSpeed(cPlayer* player, cChooseTarget* target) {
    float speed = -1.0f;
    if (mHasSpeedScale)
        speed = player->GetScaledRunSpeed(mSpeedScale);
    else
        speed = CalculateMovementSpeed(player, target, -1, 0);
    return speed;
}

// The speed to move at, kept between the player's run rate and their fastest. A speed below 0 asks
// for the one worked out for the goal.
float cGoalMovement::LimitSpeed(cPlayer* player, float speed, cChooseTarget* target) {
    if (speed < 0.0f)
        speed = GetMovementSpeed(player, target);
    float slowest = player->GetRunRate(kPaceWalk);
    float fastest = player->mFloat72C;
    if (mTopSpeed > 0.0f)
        fastest = mTopSpeed;
    if (mMode != kModeTurn && mMode != kModeStep && mLowestSpeed > 0.0f)
        slowest = mLowestSpeed;
    if (mUnkFlag17) {
        if (!mUseTopSpeed && !target)
            fastest *= 1.15f;
    }
    float result = CLAMP(speed, slowest, fastest);
    if (mMode == kModeFacing) {
        float blend = player->GetTuningBlend(74);
        const float least = 0.5f;
        const float most = 1.5f;
        float factor = Interpolate(least, blend, most);
        result *= factor;
    }
    return result;
}

// The speed that brings the player to the destination at the time they are to be there, else the one
// they run at for the goal. A start from standing is taken off first: its time and how far it goes.
// measure, when given, gets the distance that is left, or -1 without a time to be there.
float cGoalMovement::CalculateMovementSpeed(cPlayer* player, cChooseTarget* target, int setup,
                                            float* measure) {
    float speed = 0.0f;
    if (measure)
        *measure = -1.0f;
    if (mHasTimeToArrive) {
        COORD3 position;
        float heading;
        unsigned int kind;
        GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
        bool hasStart = false;
        float startTime = 0.0f;
        float startLength = 0.0f;
        float now = GetMovementRequestScene(this)->GetFrameTime();
        if (target)
            now += target->mPlanTime;
        float left = mTimeToArrive - now;
        float distance = Length(Subtract(GetMovementDestination(), player->GetGroundPosition()));
        if (!IsAnimationCode9Or11(player, target)) {
            if (mMode == 0) {
                int mode = ChooseMode(player, target);
                if (mode == kModeJog || mode == kModeRun || mode == kModeBaseRun) {
                    hasStart = true;
                    startTime = 0.15f;
                    startLength = 1.8f * 12.0f;
                }
            } else if (mMode == kModeJog || mMode == kModeRun || mMode == kModeBaseRun) {
                if (setup == -1)
                    setup = GetMovementSetup();
                player->mChooserValues.UsePlan();
                float wayHeading = GetHeading(Subtract(GetMovementDestination(), position));
                float startHeading = GetHeadingToDestination(player, target);
                float finalHeading = GetFinalHeading(player, target, wayHeading);
                SetRunValues(player, heading, startHeading, finalHeading, wayHeading,
                             5.5f * 39.37008f, -1.0f);
                float time = 0.0f;
                COORD3 end = gZeroCoord3;
                cChooseTarget plan;
                if (target)
                    plan.Set(target);
                else
                    plan.Set(player);
                unsigned int animation = GetAnimationForMode(mMode, kind);
                player->mNodes618[0]->PlayAhead(&plan, animation, gStartEvent, &time, &end, 0, 0,
                                                cAnimationNode::kOwnSpace);
                hasStart = true;
                player->mChooserValues.Restore();
                startTime = time;
                startLength = FlatLength(end);
            }
        }
        if (hasStart) {
            const float margin = 12.0f;
            if (distance > startLength + margin) {
                distance -= startLength;
                left -= startTime;
            } else {
                float part = distance / (startLength + margin);
                left -= part * startTime;
                distance = margin;
            }
            if (left == 0.0f)
                speed = 500.0f;
            else
                speed = distance / left;
        } else {
            if (left == 0.0f)
                speed = 500.0f;
            else
                speed = distance / left;
        }
        if (speed <= 0.0f)
            speed = 500.0f;
        if (measure)
            *measure = distance;
    } else {
        speed = player->GetRunRate(GetMovementSetup());
        if (mMode == kModeJog)
            speed *= gJogSpeedPart;
        else if (mMode == kModeStep)
            speed *= gStepSpeedPart;
    }
    return speed;
}

// Which of the player's gaits a speed falls to: 0 a walk, 1 a jog, 2 a run. The speed at which a run
// would become a sprint is worked out as well, but nothing uses it.
int cGoalMovement::GetGait(cPlayer* player, float speed) {
    float walk = player->mFloat720;
    float jog = player->mFloat724;
    float run = player->mFloat728;
    float sprint = player->mFloat72C;
    float jogFrom = (walk + jog) * 0.5f;
    float runFrom = (jog + run) * 0.5f;
    float sprintFrom = (run + sprint) * 0.5f;
    int gait;
    if (speed < jogFrom)
        gait = 0;
    else if (speed < runFrom)
        gait = 1;
    else
        gait = 2;
    return gait;
}

// Hands the running animations what they are chosen and blended by. Returns how fast they are to play,
// or -1 for their own speed when there is no time to be there. The last argument, the speed the player
// wants before it is limited or -1, is not read.
float cGoalMovement::SetRunValues(cPlayer* player, float heading, float startHeading,
                                  float finalHeading, const float wayHeading, float speed,
                                  float) {
    player->mChooserValues.SetInUse(kValue43, IsBehind(heading, wayHeading, finalHeading));
    player->mChooserValues.SetValue(kValue02, startHeading);
    player->mChooserValues.SetValue(kValueDiveDirection, startHeading);
    player->mChooserValues.SetInUse(kValue03, GetGait(player, speed));
    player->mChooserValues.SetValue(kValue01, speed);
    float turn = AngleBetween(finalHeading, wayHeading);
    player->mChooserValues.SetValue(kValueMedDistDirection, turn);
    float rate = -1.0f;
    if (mHasTimeToArrive) {
        float slow = (player->mFloat720 + player->mFloat724) * 0.5f;
        float run = player->mFloat728;
        rate = 1.0f;
        float slowRate = speed / slow;
        if (slowRate < 1.0f) {
            rate = slowRate;
        } else {
            float runRate = speed / run;
            if (runRate > 1.0f)
                rate = runRate;
        }
        rate = CLAMP(rate, 0.5f, 2.0f);
    }
    return rate;
}

// The heading from where the player starts to the destination. In four animations they are two feet
// farther on before they can turn.
float cGoalMovement::GetHeadingToDestination(cPlayer* player, cChooseTarget* target) {
    COORD3 position;
    float heading;
    unsigned int kind;
    GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
    float step = 0.0f;
    if (kind == 0x8BE34829 || kind == 0x152396E5 || kind == 0xB98F3D5B || kind == 0xBC3E4517)
        step = 24.0f;
    float result = GetHeadingAfterStep(position, GetMovementDestination(), heading, step);
    return result;
}

// The way the player is to face once there: at the ball for a catch, else the way the goal asks for.
// Without either it is the heading given.
float cGoalMovement::GetFinalHeading(cPlayer* player, cChooseTarget* target, float heading) {
    float result = heading;
    if (mGoal->mAction->mKind == 6) {
        cBallActor* ball = player->mScene->mBall;
        if (ball) {
            COORD3 position;
            GetStart(player, target, &position, 0, 0, 0, 0, 0);
            result = GetHeading(Subtract(ball->GetPosition(), position));
        }
    } else if (HasMovementDirection()) {
        result = GetHeading(GetMovementDirection());
    }
    return result;
}

// The heading from one point to another once the player has taken a step the way they face.
float cGoalMovement::GetHeadingAfterStep(COORD3 from, COORD3 to, float heading, float step) {
    if (step != 0.0f)
        AddTo(from, Scale(HeadingDirection(heading), step));
    float result = GetHeading(Subtract(to, from));
    return result;
}

// How hard the running animation leans into a curve, from the curvature of the path: nothing for a
// slight bend, at most a half. A curvature below 0 comes out as nothing too.
float cGoalMovement::GetTurnForCurvature(float curvature) {
    float sign = Sign(curvature);
    const float scale = 150.0f;
    const float dead = 0.2f;
    float result = curvature * scale - dead;
    result = CLAMP(result, 0.0f, 0.5f);
    result *= sign;
    return result;
}

// How far the player may be turned from the way to go before the turn has to be played first: 45
// degrees, 80 for three of the move modes and for a catch that takes hard running, 135 for a runner.
float cGoalMovement::GetTurnLimit(cPlayer* player) {
    float limit = 45.0f * (3.141593f / 180.0f);
    if (IsRunner(player)) {
        limit = 135.0f * (3.141593f / 180.0f);
    } else {
        cMoveGoal* move = mGoal->mAction->GetMoveGoal();
        if (move) {
            switch (move->GetMode()) {
            case 2:
            case 22:
            case 23:
                limit = 80.0f * (3.141593f / 180.0f);
                break;
            }
        }
        cCatchGoal* goal = mGoal->mAction->GetCatch();
        if (goal && mHasTimeToArrive && mHasDestination) {
            COORD3 position = player->GetGroundPosition();
            float now = player->mScene->GetFrameTime();
            float left = mTimeToArrive - now;
            if (left > 0.5f) {
                float distance = Length(Subtract(GetDestination(), position));
                float needed = distance / left;
                float middle = (player->mFloat728 + player->mFloat72C) * 0.5f;
                if (needed > middle)
                    limit = 80.0f * (3.141593f / 180.0f);
            }
        }
    }
    return limit;
}

// Chooses a fallback animation from the player's slot and recorded base.
void cGoalMovement::SetFallbackMovementAnimation(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    if (player->mSlot == 9) {
        if (player->cPlayerRunner::mInt30 == -1)
            node->SetState(0x94C34DBD, false, 0);
        else
            node->SetState(0x0E42832C, false, 0);
    } else {
        node->SetState(0xEA68D008, false, 0);
    }
}

// The animation a movement mode plays, from the one the player is in now.
unsigned int cGoalMovement::GetAnimationForMode(int mode, unsigned int kind) {
    unsigned int animation = 0;
    switch (mode) {
    case kModeTurn:
        animation = 0x58A2B20F;
        break;
    case kModeStep: {
        animation = 0x12A7B064;
        cCatchGoal* goal = mGoal->mAction->GetCatch();
        if (goal && goal->IsWaitOver())
            animation = 0xEF34393E;
        break;
    }
    case kModeJog:
        if (kind == 0xC96D745B || kind == 0x7133B4CB || kind == 0x8EF65025)
            animation = 0xEA68D008;
        else if (kind == 0x3453C76B || kind == 0x44D39191)
            animation = 0x2D9F492A;
        else
            animation = 0x67A49CBA;
        break;
    case kModeRun:
    case kModeBaseRun:
        if (kind == 0xC96D745B || kind == 0x7133B4CB || kind == 0x8EF65025)
            animation = 0xEA68D008;
        else if (kind == 0xA713FF5B || kind == 0xCA0C5FC1)
            animation = 0x67A49CBA;
        else
            animation = 0x2D9F492A;
        break;
    case kModeFacing:
        animation = 0x6A939117;
        break;
    case kModeStand:
    case kModeNone:
        animation = 0;
        break;
    }
    return animation;
}

// Lists the animation ids for a movement mode in the order used by the chooser.
int cGoalMovement::GetCandidateAnimationIds(int mode, unsigned int* animationIds) {
    int count = 0;
    switch (mode) {
    case kModeStand:
        AddCandidateAnimationId(animationIds, 0xEA68D008, &count);
        AddCandidateAnimationId(animationIds, 0x0E42832C, &count);
        break;
    case kModeTurn:
        AddCandidateAnimationId(animationIds, 0x58A2B20F, &count);
        break;
    case kModeStep:
        AddCandidateAnimationId(animationIds, 0x12A7B064, &count);
        break;
    case kModeJog:
        AddCandidateAnimationId(animationIds, 0x67A49CBA, &count);
        break;
    case kModeRun:
    case kModeBaseRun:
        AddCandidateAnimationId(animationIds, 0x2D9F492A, &count);
        break;
    case kModeFacing:
        break;
    }
    return count;
}

// Keeps the candidate count in step with the animation ids written for the chooser.
void cGoalMovement::AddCandidateAnimationId(unsigned int* animationIds, unsigned int animationId, int* count) {
    animationIds[(*count)++] = animationId;
}

// Sends a fielder round a teammate who stands in the way: to a point three feet beside the teammate
// first, on the side the ball is on, or home plate for a fielder who has the ball.
void cGoalMovement::AvoidTeammate(cPlayer* player, cTPScene* scene) {
    if (mAlternateMovement || mMode == kModeFacing || IsRunner(player))
        return;
    int slot = player->mSlot;
    if (slot > kSlotRunnerThird || mRunnerToTag || mHasTimeToArrive || IsAnimationCode12(player, 0))
        return;
    cMoveGoal* move = mGoal->mAction->GetMoveGoal();
    if (move && (move->GetMode() == 2 || move->GetMode() == 22 || move->GetMode() == 23))
        return;
    COORD3 destination = GetDestination();
    COORD3 position = player->GetGroundPosition();
    COORD3 way = Subtract(destination, position);
    float distance = GroundLengthSquared(way);
    if (distance < 24.0f * 24.0f)
        return;
    for (int i = 0; i <= kSlotRunnerThird; i++) {
        if (i == slot)
            continue;
        cPlayer* other = scene->GetPlayer(i);
        if (!other)
            continue;
        unsigned int kind = other->mNodes618[0]->mKindId;
        if (kind == 0x53CFCF84 || kind == 0x232076BC)
            continue;
        if (!IsAnimationCode3_4_7Or16(other, 0))
            continue;
        COORD3 spot = other->GetGroundPosition();
        COORD3 toSpot = Subtract(spot, position);
        float spotDistance = GroundLengthSquared(toSpot);
        float range = MIN(gAvoidRangeSquared, distance);
        if (spotDistance >= range)
            continue;
        float part = DotProduct(toSpot, way) / distance;
        if (part <= 0.0f || part >= 1.0f)
            continue;
        COORD3 nearest = Add(position, Scale(way, part));
        if (FlatDistanceSquared(nearest, spot)
            >= (gAvoidWidth * 12.0f) * (gAvoidWidth * 12.0f))
            continue;
        bool onRight = true;
        cBallActor* ball = scene->mBall;
        if (ball) {
            if (ball->mAttachedPlayer == player) {
                COORD3 toPlate = Subtract(gZeroCoord3, nearest);
                if (GroundLengthSquared(toPlate) > 24.0f * 24.0f)
                    onRight = CrossProduct(way, toPlate).y < 0.0f;
            } else {
                COORD3 toBall = Subtract(ball->mPosition, nearest);
                if (GroundLengthSquared(toBall) > 24.0f * 24.0f)
                    onRight = CrossProduct(way, toBall).y < 0.0f;
            }
        }
        COORD3 toOther = Subtract(other->GetGroundPosition(), position);
        COORD3 line = Subtract(destination, position);
        float offset = onRight ? gAvoidOffset : -gAvoidOffset;
        mAlternatePoint = Add(position, ProjectOnto(toOther, line));
        AddTo(mAlternatePoint, Scale(CrossProduct(Normalize(line), gUnitY), offset));
        mAlternateAllowance = 5;
        mAlternateSetup = GetMovementSetup();
        mAlternateDirection = Subtract(destination, mAlternatePoint);
        mAlternateMovement = 1;
        mHasAlternateDirection = 1;
        return;
    }
}

// Reads the selected destination, including the alternate target when active.
COORD3 cGoalMovement::GetMovementDestination() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mAlternatePoint;
    }
    return mDestination;
}

// Distinguishes a direction supplied with the request from the alternate direction choice.
int cGoalMovement::HasMovementDirection() {
    if (mMode == kModeTurn || mMode == kModeStep)
        return mHasDirection;
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mHasAlternateDirection;
    }
    return mHasDirection;
}

// Uses the requested direction for modes 2 and 4, even when the alternate target is active.
COORD3 cGoalMovement::GetMovementDirection() {
    if (mMode == kModeTurn || mMode == kModeStep)
        return mDirection;
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mAlternateDirection;
    }
    return mDirection;
}

// Supplies the allowance used to choose movement for the active target.
int cGoalMovement::GetMovementAllowance() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mAlternateAllowance;
    }
    return mAllowance;
}

// Supplies the setup choice used for the active target.
int cGoalMovement::GetMovementSetup() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mAlternateSetup;
    }
    return mPace;
}

// Clears a pending alternate move so the request can be evaluated again.
int cGoalMovement::ClearAlternateMovement() {
    if (mAlternateMovement) {
        mAlternateMovement = 0;
        mStage = 0;
        mMode = 0;
        mPathPlace = 0.0f;
        ++mAlternateCount;
        return 1;
    }
    return 0;
}

// Uses selection status 2 when there is no pending alternate move to clear.
int cGoalMovement::ClearAlternateMovementForSelection() {
    if (mAlternateMovement) {
        mAlternateMovement = 0;
        mStage = 0;
        mMode = 0;
        mPathPlace = 0.0f;
        ++mAlternateCount;
        return 1;
    }
    return 2;
}

// Plans the way there: the turn or the start the player still has to make, then the move at its speed,
// up to time seconds or to the end. Gives the points the player passes, and moves the target on to
// where and when it ends.
void cGoalMovement::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                   COORD3* points, int* selection, int pointCount) {
    float left = 0.0f;
    bool limited = false;
    bool placed = false;
    if (time > 0.0f) {
        left = time;
        limited = true;
    }
    int mode = mMode;
    if (mode == 0)
        mode = ChooseMode(player, target);
    float speed = LimitSpeed(player, -1.0f, target);
    if (mode == kModeNone || mode == kModeStand) {
        target->PlaceAt(GetDestination());
        if (points) {
            COORD3 middle = gZeroCoord3;
            middle.y = player->mAppearance.mHeight * 0.5f;
            points[0] = Add(GetDestination(), middle);
        }
    } else {
        COORD3 position = gZeroCoord3;
        bool turning = false;
        cAnimationNode* node = player->mNodes618[0];
        float heading = 0.0f;
        unsigned int kind = 0;
        GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
        unsigned int animation = GetAnimationForMode(mode, 0);
        int shortStep = 0;
        if (mStage > 2) {
            if (kind == 0x998C3D11) {
                turning = true;
            } else if (kind == 0x88FFB3F9) {
                turning = true;
                shortStep = 1;
            }
        } else {
            if (gPlanCode10 && IsAnimationCode10(player, target) && node->mUnk83C) {
                float played = 0.0f;
                if (limited) {
                    if (left > 0.0001f) {
                        played = left;
                        node->PlayAhead(target, node->mUnk83C, gStartEvent, &played, pointCount,
                                        selection, points, 0, 0,
                                        cAnimationNode::kMoveState | cAnimationNode::kLimitTime);
                        left -= played;
                    }
                } else {
                    node->PlayAhead(target, node->mUnk83C, gStartEvent, &played, pointCount,
                                    selection, points, 0, 0, cAnimationNode::kMoveState);
                }
                placed = true;
                target->AddPlanTime(played);
            }
            float limit = GetTurnLimit(player);
            float direction = 0.0f;
            if (ShouldFinishTurn(player, target, GetDestination(), GetDestination(), &direction, 0,
                                 &shortStep, limit, 0)) {
                player->mChooserValues.SetValue(kValue22, direction);
                player->mChooserValues.SetInUse(kValue42, IsRunner(player));
                turning = true;
            }
        }
        if (turning) {
            unsigned int turn = shortStep ? 0x88FFB3F9 : 0x998C3D11;
            float played = 0.0f;
            if (limited) {
                if (left > 0.0001f) {
                    played = left;
                    node->PlayAhead(target, turn, gStartEvent, &played, pointCount, selection,
                                    points, 0, 0,
                                    cAnimationNode::kMoveState | cAnimationNode::kLimitTime);
                    left -= played;
                }
            } else {
                // EA's bug: a plan to the end takes the full turn, even where the player will make
                // the short one.
                node->PlayAhead(target, 0x998C3D11, gStartEvent, &played, pointCount, selection,
                                points, 0, 0, cAnimationNode::kMoveState);
            }
            placed = true;
            target->AddPlanTime(played);
        }
        if (mode != kModeTurn) {
            if (mStage <= 2) {
                float wayHeading = GetHeading(Subtract(GetMovementDestination(), position));
                float startHeading = GetHeadingToDestination(player, target);
                float endHeading = GetFinalHeading(player, target, wayHeading);
                SetRunValues(player, heading, startHeading, endHeading, wayHeading, speed, -1.0f);
            }
            float played = 0.0f;
            if (limited) {
                if (left > 0.0001f) {
                    played = left;
                    node->PlayAhead(target, animation, gStartEvent, &played, pointCount, selection,
                                    points, 0, 0,
                                    cAnimationNode::kMoveState | cAnimationNode::kLimitTime);
                    left -= played;
                }
            } else {
                node->PlayAhead(target, animation, gStartEvent, &played, pointCount, selection,
                                points, 0, 0, cAnimationNode::kMoveState);
            }
            placed = true;
            target->AddPlanTime(played);
        }
        position = target->GetPoint();
        VectorHermiteCurve curve;
        if (mode == kModeBaseRun) {
            curve.Reset(0.05f);
            if (mStage > 3) {
                curve.AppendCurve(mCurve);
            } else {
                COORD3 start = GetStartTangent(player, target, speed);
                COORD3 end = GetEndTangent(player, target, speed);
                curve.AppendPoint(position, start);
                curve.AppendPoint(GetDestination(), end);
            }
        }
        if (limited) {
            if (left > 0.0001f) {
                float distance = speed * left;
                float facing = 0.0f;
                COORD3 place = gZeroCoord3;
                if (mode == kModeBaseRun) {
                    float at = curve.FindDistance(mPathPlace, distance);
                    if (at >= 1.0f) {
                        float length = curve.GetLength(0, mPathPlace);
                        length = MIN(length, distance);
                        left = length / speed;
                        left = MIN(left, time);
                    }
                    facing = GetHeading(curve.EvaluateDerivative(at));
                    place = curve.EvaluatePosition(at);
                } else {
                    facing = HeadingTo(position, GetDestination());
                    float length = Length(Subtract(GetDestination(), position));
                    if (length <= distance) {
                        place = GetDestination();
                        left = length / speed;
                    } else {
                        place = Add(position,
                                    Scale(Normalize(Subtract(GetDestination(), position)), distance));
                    }
                }
                target->PlaceAt(place);
                if (points) {
                    place.y = player->mAppearance.mHeight * 0.5f;
                    points[0] = place;
                }
                placed = false;
                target->Face(facing);
                target->AddPlanTime(left);
            }
        } else {
            // Kept at 0 for a run facing another way, which has no case below.
            float runTime = 0.0f;
            COORD3 point = target->GetPoint();
            COORD3 way = Subtract(GetDestination(), point);
            float endHeading = GetEndHeading(player, target);
            switch (mode) {
            case kModeStand: // these two have been dealt with above
            case kModeNone:
                runTime = 0.0f;
                break;
            case kModeTurn:
            case kModeStep:
                runTime = Length(way) / speed;
                break;
            case kModeJog:
            case kModeRun:
                runTime = Length(way) / speed;
                break;
            case kModeBaseRun:
                runTime = curve.GetLength(0, mPathPlace) / speed;
                break;
            }
            target->AddPlanTime(runTime);
            target->PlaceAt(GetDestination());
            if (points) {
                COORD3 middle = gZeroCoord3;
                middle.y = player->mAppearance.mHeight * 0.5f;
                points[0] = Add(GetDestination(), middle);
            }
            placed = false;
            target->Face(endHeading);
        }
    }
    if (points && !placed) {
        for (int i = 1; i < pointCount; i++) {
            points[i].x = points[0].x;
            points[i].y = 0.0f;
            points[i].z = points[0].z;
        }
    }
    target->SetSpeed(speed);
    if (mMode == kModeNone || mMode == kModeStand || mMode == kModeTurn)
        target->SetAnimationCode(3);
    else
        target->SetAnimationCode(9);
    target->mUnkD8 = 1;
}

// Whether another request asks for the same move as this one, already under way.
bool cGoalMovement::HasSameMovement(cGoalMovement* other, cPlayer* player, cChooseTarget* target) {
    if (mMode == 0)
        return false;
    float range = player->GetMovementRange(mAllowance, 1);
    if (!other)
        return false;
    if (mMode == kModeBaseRun) {
        if (Abs(mTimeLimit - other->mTimeLimit) > 0.05f)
            return false;
        if (mPace != other->mGoal->mPace)
            return false;
        if (!mHasDestination)
            return false;
        if (FlatLengthSquared(Subtract(GetDestination(), other->GetDestination())) > range)
            return false;
        if (other->mHasDirection) {
            float heading = GetHeading(mDirection);
            float otherHeading = GetHeading(other->mDirection);
            // EA's bug: the absolute value is taken of the comparison, and it is the wrong way round.
            // Only a turn of 10 degrees or more to one side passes.
            if (Abs(AngleBetween(heading, otherHeading) < 10.0f * (3.141593f / 180.0f)))
                return false;
        }
    } else {
        if (mPace != other->mGoal->mPace)
            return false;
        if (!mHasDestination)
            return false;
        if (FlatLengthSquared(Subtract(GetDestination(), other->GetDestination())) > range)
            return false;
        if (mHasSpeedScale && other->mHasSpeedScale && Abs(mSpeedScale - other->GetSpeedScale()) > 0.05f)
            return false;
        if (mHasTimeToArrive && other->mHasTimeToArrive && Abs(mTimeToArrive - other->GetTimeToArrive()) > 0.15f)
            return false;
        return true;
    }
    cPlayerAction* next = mAction->GetNext();
    cPlayerAction* otherNext = other->mAction->GetNext();
    if (!next && !otherNext)
        return true;
    if (next && otherNext && next->HasSameGoal(otherNext, player, target))
        return true;
    return false;
}

// Starts the kind-0 payload with no selection or animation stage carried over.
void cSwingGoal::Reset() {
    mEvent = 9;
    mSwingKind = 0;
    mUnk4C = 0;
}

// Swings the bat (0), or checks the swing: 1 plays the check over the swing first, 2 goes straight
// to bringing the bat back.
int cSwingGoal::Update(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    switch (mSwingKind) {
    case -1:
        break;
    case 0:
        node->SetState(0x53CFCF84, false, 0);
        if (node->mKindId == 0x53CFCF84)
            return 0;
        break;
    case 1:
        node->SetState(0x294A8535, false, 0);
        if (node->mUnk83C == 0x294A8535)
            break;
        // Falls through: once the check has played, the bat comes back.
    case 2:
        switch (mUnk4C) {
        case 0:
            node->SetState(0x18AC23C2, false, 0);
            if (node->mUnk83C == 0x18AC23C2) {
                mUnk4C = 1;
                return 1;
            }
            break;
        case 1:
            if (node->mKindId == 0x18AC23C2) {
                mUnk4C = 2;
                return 0;
            }
            break;
        }
        break;
    }
    return 1;
}

// Plans the swing up to an event, with the player where they are.
void cSwingGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                  COORD3* points, int* selection, int pointCount) {
    if (event == 1)
        event = mEvent;
    int blended = 0;
    unsigned int key = GetEventKey(event, &blended);
    int flags = 0;
    if (blended)
        flags = 4;
    if (mSwingKind == 0)
        target->SetKind(0x53CFCF84);
    float left = 0.0f;
    player->mNodes618[0]->PlayAhead(target, 0x53CFCF84, key, &left, flags | 2);
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
    FillPoints(target, pointCount, selection, points);
}

// The animation event behind an event number, as this goal plays it, and whether it is to be
// looked for with the animations blended.
unsigned int cSwingGoal::GetEventKey(int event, int* blended) {
    unsigned int key = 0;
    *blended = 0;
    switch (event) {
    case 2:
        key = gEndEvent;
        break;
    case 8:
        key = 0x9DB287CD;
        break;
    case 9:
        key = 0xC45471DE;
        break;
    case 10:
        key = 0x9DB287CD;
        *blended = 1;
        break;
    case 11:
        key = 0xA47337B4;
        break;
    case 12:
        key = 0xA47337B4;
        *blended = 1;
        break;
    }
    return key;
}

// Clears the state inherited from a previous movement comparison.
void cFollowGoal::Reset() {
    mFollowsPlayer = 0;
    mEvent = 2;
    mUnk60 = 0;
    mUnk64 = 0;
    mOtherPlayer = 0;
    mUnk50 = gZeroCoord3;
    mUnk68 = 0;
    mUnk6C = 0;
}

// Keeps an alternate player and saves its movement destination when available.
cFollowGoal* cFollowGoal::SetAlternatePlayer(cPlayer* player, int enabled) {
    mFollowsPlayer = enabled;
    mOtherPlayer = player;
    cPlayerAction* action = player->mActions;
    if (action && action->GetGoal()->mHasDestination)
        mUnk50 = action->GetGoal()->GetDestination();
    return this;
}

// Sets the point on the ground to run to.
cFollowGoal* cFollowGoal::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    return this;
}

// Uses the shared direction setter for this action payload.
cFollowGoal* cFollowGoal::SetDirection(COORD3 direction) {
    cMovementRequest::SetDirection(direction);
    return this;
}

// Runs with the other player, eyes on them. Done when the other player is taken off the field.
int cFollowGoal::Update(cPlayer* player) {
    int result = 1;
    if (mOtherPlayer->mModelNoPose) {
        if (player->mWatchingBall) {
            player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
            player->SetWatchingBall(0);
        }
        return 0;
    }
    if (mOtherPlayer) {
        player->SetWatchingBall(1);
        player->LookAt(mOtherPlayer, 0.2f, 0, 0);
    }
    cChooseCache& cache = gChooseCache;
    if (!cache.FindOwner(player)) {
        if (mFollowsPlayer && !mUnk60) {
            result = UpdateWithAlternateMovement(player, mOtherPlayer);
        } else {
            result = UpdateAtBase(player, mOtherPlayer);
            mUnk60 = 0;
        }
    }
    return result;
}

// Has a fielder who waits by a base with a runner near tag them, or else step to where the runner has
// to come past. Returns 0 once the tag is done.
int cFollowGoal::UpdateAtBase(cPlayer* player, cPlayer* otherPlayer) {
    cAnimationNode* node = player->mNodes618[0];
    if (!mUnk64)
        mUnk64 = TryTag(player, otherPlayer, 0, 1, 1) != 0;
    if (mUnk64) {
        float time = node->GetAnimationTime(0);
        if (mOtherPlayer->GetFlag04_2() || time > 0.8f) {
            if (player->mWatchingBall) {
                player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
                player->SetWatchingBall(0);
            }
            return 0;
        }
    } else {
        player->mChooserValues.SetInUse(kValue15, 1);
        COORD3 position = player->GetGroundPosition();
        COORD3 otherPosition = otherPlayer->GetGroundPosition();
        int base;
        int previousSide;
        float distance;
        if (FindBaseWithRunner(player, otherPlayer, &base, &previousSide, &distance)) {
            COORD3 corner;
            if (!IsClearOfBase(base, &position, previousSide, &corner)) {
                if (!mMovement->mHasDestination) {
                    mMovement->Reset();
                    mMovement->mRunnerToTag = otherPlayer;
                    mMovement->SetDestination(corner);
                    mMovement->SetDirection(Subtract(otherPosition, position));
                    PassPace(3);
                    PassAllowance(5);
                }
                int result = mMovement->Update(player);
                if (result == 0 || result == 2) {
                    mMovement->ClearResult();
                    node->SetState(0xEA68D008, false, 0);
                }
            } else {
                mMovement->ClearResult();
                node->SetState(0xEA68D008, false, 0);
            }
        } else {
            node->SetState(0xEA68D008, false, 0);
        }
    }
    return 1;
}

// Runs the alternate update using the movements of both players.
int cFollowGoal::UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer) {
    return EvaluateAlternateMovement(player, otherPlayer);
}

// Runs the player after the other one, to where that one will be in half a second, and tags them on
// getting there. Returns 0 once the tag is done.
int cFollowGoal::EvaluateAlternateMovement(cPlayer* player, cPlayer* otherPlayer) {
    cAnimationNode* node = player->mNodes618[0];
    COORD3 position = otherPlayer->GetGroundPosition();
    float heading = otherPlayer->mNodes618[0]->GetHeading();
    float speed = otherPlayer->GetSpeed();
    float part = 1.0f;
    if (IsAnimationCode10(otherPlayer, 0) || IsAnimationCode12(otherPlayer, 0))
        part = 0.2f;
    if (IsAnimationCode3_4_7Or16(otherPlayer, 0))
        part = 0.0f;
    // Changes nothing: part is one of the three values above.
    part = CLAMP(part, 0.0f, 1.0f);
    float time = 0.5f;
    COORD3 ahead = Add(position, Scale(Scale(Scale(HeadingDirection(heading), speed), part), time));
    mMovement->SetDestination(ahead);
    PassPace(mPace);
    if (IsChasingRunner(player, otherPlayer) == 1)
        mMovement->mMode = kModeFacing;
    else
        mMovement->mMode = kModeRun;
    if (mUnk64) {
        float time = node->GetAnimationTime(0);
        if (mOtherPlayer->GetFlag04_2() || time > 0.8f) {
            if (player->mWatchingBall) {
                player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
                player->SetWatchingBall(0);
            }
            return 0;
        }
    } else {
        mMovement->mRunnerToTag = otherPlayer;
        int result = mMovement->Update(player);
        if (result == 3) {
            mUnk64 = 1;
        } else if (result == 0 || result == 2) {
            node->SetState(0xEA68D008, false, 0);
            mUnk64 = 0;
            mUnk60 = 1;
            mMovement->ClearResult();
        }
    }
    return 1;
}

// Supplies the default movement points and clears the skipped-selection flag.
void cFollowGoal::SelectMovement(cPlayer*, cChooseTarget* target, int, float, COORD3* points,
                                   int* selection, int pointCount) {
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 0;
}

// Compares alternate movement for the same player within the ground-plane tolerance.
bool cFollowGoal::HasSameAlternateMovement(const cFollowGoal* other) const {
    if (other && (other->mFollowsPlayer == mFollowsPlayer || mUnk64) &&
        other->mOtherPlayer && other->mOtherPlayer == mOtherPlayer) {
        return FlatLengthSquared(Subtract(mUnk50, other->GetAlternateDestination())) <= 14400.0f;
    }
    return false;
}

// Starts a kind-7 action without a movement choice.
void cPlaceGoal::Reset() {
    mEvent = 0;
}

// Puts the player at the destination at once, facing the direction when there is one.
int cPlaceGoal::Update(cPlayer* player) {
    if (mHasDestination) {
        if (mHasDirection) {
            float heading = GetHeading(mDirection);
            PlacePlayer(player, GetDestination(), &heading);
        } else {
            PlacePlayer(player, GetDestination(), 0);
        }
    }
    return 2;
}

// Plans the player standing at the destination, with no time gone by.
void cPlaceGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int, float,
                                  COORD3* points, int* selection, int pointCount) {
    target->mKindId = GetStandAnimation(player);
    target->mTime = 0.0f;
    target->mFlags = cAnimationState::kHasTime | cAnimationState::kHasKind;
    target->PlaceAt(GetDestination());
    if (mHasDirection) {
        float heading = GetHeading(mDirection);
        target->Face(heading);
    }
    target->SetSpeed(0.0f);
    target->AddPlanTime(0.0f);
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

// Whether another goal of this kind puts the player within two feet of the same point.
bool cPlaceGoal::HasSameGoal(const cPlaceGoal& other) {
    return FlatLengthSquared(Subtract(other.GetDestination(), GetDestination())) < 576.0f;
}

// Stops everything the player is playing, moves them there and has them look straight ahead. In
// scene mode 7 the pitcher is put on the ground at that spot, so that they stand on the mound.
void PlacePlayer(cPlayer* player, const COORD3& position, const float* heading) {
    cAnimationNode** nodes = player->mNodes618;
    nodes[2]->SetState(0, false, 0);
    nodes[1]->SetState(0, false, 0);
    cAnimationNode* node = player->mNodes618[0];
    node->StartState(GetStandAnimation(player), 0.0f, 0);
    player->mChooserValues.SetValue(kValue01, 0.0f);
    if (player->mSlot == kSlotPitcher && player->mScene->mMode == 7) {
        COORD3 ground = position;
        cStadium* stadium = player->mScene->mStadium;
        ground.y = stadium->GetHeight(position);
        player->SetPosition(ground);
        player->SetVec320(position);
    } else {
        player->SetPosition(position);
        player->SetVec320(position);
    }
    player->GetPose()->SetPosition(position);
    if (heading) {
        COORD3 angles = gZeroCoord3;
        angles.y = *heading;
        player->SetVec32C(angles);
        player->SetWrappedHeading(*heading);
    }
    player->RefreshClient();
    player->LookAt((cSceneObject*)0, 1.0f / 60.0f, 0, 0);
}

// The batter waits for a pitch, runners stand off their base, the pitcher holds the ball. Fielders
// share one animation.
unsigned int GetStandAnimation(cPlayer* player) {
    switch (player->mSlot) {
    case kSlotBatter:
        return 0x94C34DBD;
    case kSlotRunnerFirst:
    case kSlotRunnerSecond:
    case kSlotRunnerThird:
    case kSlotOnDeck:
        return 0x0E42832C;
    case kSlotPitcher:
        return 0xFFE46816;
    case kSlotDugout:
    case 17:
        return 0xB632DA95;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    default:
        return 0xEA68D008;
    }
}
