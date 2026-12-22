// Movement goals share the layout set by the retail action initializer at 0x8027A84C.
// The grouping and original file edges in animation_all are provisional.
#include "common/animation/movementgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/animation/catchgoal.h"
#include "common/ai/physics/ball.h"
#include "common/animation/matrixchooser.h"
#include "common/animation/playeridchooser.h"
#include "gamelib/animlib/animgraph.h"


extern "C" cPlayer* GetMovementRequestOwner(const cMovementRequest* request);
extern "C" int fn_80299100(cActionGoal13* goal, cPlayer* player, cPlayer* otherPlayer);
extern "C" bool fn_8028F610(cGoalMovement* request, cPlayer* player);
extern "C" void fn_802977FC(cGoalMovement* request, cPlayer* player, cChooseTarget* target,
                            int event, float time, COORD3* points, int* selection, int pointCount);
// The speeds of the run list's animations, and whether each set of them has been measured.
extern int gRunSpeedsMeasured[2];
extern float gRunSpeeds[2][5];

// The heading the way to the destination ends in.
extern "C" float fn_8028FAEC(cGoalMovement* request, cPlayer* player, cChooseTarget* target);
extern "C" bool fn_802987C8(cGoalMovement* request, cGoalMovement* other, cPlayer* player, cChooseTarget* target);

// Clears the base target and options when an action starts using movement kind 4.
void cMovementGoal4::Reset() {
    mEvent = 2;
    mBase = -1;
    mFlag13 = mHasUnk54 = mUseUnk4C = 0;
    mUnk5C = -1.0f;
}

// Sets the movement point on the field plane in both requests.
cMovementGoal4* cMovementGoal4::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    mMovement->SetDestination(destination);
    return this;
}

// Targets a named base and updates the inner movement request.
cMovementGoal4* cMovementGoal4::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
    mMovement->SetBase(base);
    return this;
}

// Sends the player to a side's dugout, or to a point when one is given.
cMovementGoal4* cMovementGoal4::SetDugoutDestination(int side, const COORD3* point) {
    if (point) {
        SetDestination(*point);
    } else {
        COORD3 dugout = fn_801837F4(GetMovementRequestOwner(this)->mScene->mStadium, side);
        SetDestination(dugout);
    }
    return this;
}

// Enables the same movement option on the action payload and its inner goal.
cMovementGoal4* cMovementGoal4::EnableFlag13() {
    mFlag13 = 1;
    mMovement->SetFlag13(mFlag13);
    return this;
}

// Supplies the same direction projected onto the field plane to both requests.
cMovementGoal4* cMovementGoal4::SetDirection(COORD3 direction) {
    direction.y = 0.0f;
    cMovementRequest::SetDirection(direction);
    mMovement->SetDirection(direction);
    return this;
}

// Carries a positive motion override and the owning player's reference value into movement selection.
cMovementGoal4* cMovementGoal4::SetUnk4C(float value) {
    if (value > 0.0f) {
        mUnk4C = value;
        mUseUnk4C = 1;
    } else {
        mUseUnk4C = 0;
    }
    mMovement->SetUnk74(value);
    mMovement->SetUnk78(GetMovementRequestOwner(this)->mFloat724);
    return this;
}

// Marks the payload's extra motion value as present and forwards it to the inner goal.
cMovementGoal4* cMovementGoal4::SetUnk54(float value) {
    mHasUnk54 = 1;
    mUnk54 = value;
    mMovement->SetUnk80(value);
    return this;
}

// Updates the motion value used to compare movement requests.
cMovementGoal4* cMovementGoal4::SetUnk5C(float value) {
    mUnk5C = value;
    mMovement->SetUnk84(value);
    return this;
}

// Asks whether the prepared movement can be used for this player.
bool cMovementGoal4::IsEligible(cPlayer* player) {
    return fn_8028F610(mMovement, player);
}

// Tests the animation node selected by the inner movement request.
bool cMovementGoal4::HasUnkNodeKind() {
    return mMovement->HasUnkNodeKind();
}

// Supplies the action's setup to the inner request and keeps the resulting selection state.
int cMovementGoal4::Update(cPlayer* player) {
    PassUnk38(mUnk38);
    PassUnk34(mUnk34);
    PassUnk40(mUnk40);
    if ((unsigned int)player->mSlot < 9) {
        WatchBall(player->mScene, player, 0);
    }
    mMovement->Update(player);
    mUnk0C = mMovement->mUnk0C;
}

// Selects a movement for the animation target unless the owning action skips selection.
void cMovementGoal4::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                    COORD3* points, int* selection, int pointCount) {
    if (mAction->mSkip) {
        target->mUnkD8 = 1;
    } else {
        if (event == 1) {
            event = mEvent;
        }
        PassUnk38(mUnk38);
        PassUnk34(mUnk34);
        PassUnk40(mUnk40);
        fn_802977FC(mMovement, player, target, event, time, points, selection, pointCount);
    }
}

// Compares what the two actions request from the inner movement goal.
bool cMovementGoal4::HasSameMovement(const cMovementGoal4& other, cPlayer* player, cChooseTarget* target) {
    return fn_802987C8(mMovement, other.mMovement, player, target);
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
        runs->FindRunSpeeds(player, gRunSpeeds[set]);
        gRunSpeedsMeasured[set] = 1;
    }
    return gRunSpeeds[set][run];
}

// Initializes the inner movement selection and its optional values for a new animation action.
void cGoalMovement::Reset() {
    mFlag13 = mUseUnk7C = mUnkFlag17 = mUnkFlags15 = mUseUnk80 = mUseUnk74 = 0;
    mEvent = 2;
    mUnk4C = 0;
    mUnk50 = -1;
    mBase = -1;
    mUnkMode = -1;
    mUnk158 = 0.0f;
    mUnk15C = 0.0f;
    mUnk88 = 0.0f;
    mUnk70 = -1.0f;
    mUnk84 = -1.0f;
    mUnk78 = -1.0f;
    mUnk7C = -1.0f;
    mUnk184 = 0.0f;
    mUnk188 = 1.0f;
    mAlternateMovement = mSuppressAlternateMovement = 0;
    mUnk54 = 0;
    mUnk58 = 0;
    mUnk160 = 0;
    mUnk164 = gZeroCoord3;
    mUnk170 = gZeroCoord3;
    mUnk17C = 5;
    mUnk180 = 2;
    mHasAlternateDirection = mUnkFlag11 = 0;
    mUnk98 = 0;
    mFlag12 = 0;
}

// Clears the selected movement before evaluating a new request.
void cGoalMovement::ClearResult() {
    mUnk0C = 0;
    mUnk4C = 0;
    mUnk50 = 0;
    mUnk54 = 0;
    mUnk58 = 0;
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

// Enables a positive motion override. A nonpositive value restores ordinary selection.
cGoalMovement* cGoalMovement::SetUnk74(float value) {
    if (value > 0.0f) {
        mUnk74 = value;
        mUseUnk74 = 1;
    } else {
        mUseUnk74 = 0;
    }
    return this;
}

// Enables the override supplied by the action's extra motion value.
cGoalMovement* cGoalMovement::SetUnk80(float value) {
    mUnk80 = value;
    mUseUnk80 = 1;
    return this;
}

// Stores the motion value later used when comparing movement requests.
cGoalMovement* cGoalMovement::SetUnk84(float value) {
    mUnk84 = value;
    return this;
}

// Checks the owning player's animation node against the kind required by this movement test.
bool cGoalMovement::HasUnkNodeKind() {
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
    float heading = fn_8028FAEC(this, player, target);
    COORD3 destination = GetMovementDestination();
    float distance = Length(Subtract(destination, position));
    COORD3 tangent = MakeTangent(heading, speed, distance);
    return tangent;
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

// Evaluates the inner movement request against the current player.
int cGoalMovement::Update(cPlayer* player) {
    return SelectMovementForPlayer(player);
}

// Works out when a fielder who is to arrive at a set time must start to move, from a plan of the way
// at a middling speed.
void cGoalMovement::SetStartTime(cPlayer* player) {
    if (mUnk70 > 0.0f)
        return;
    if (mUnk70 == 0.0f
        && (IsAnimationCode3_4_7Or16(player, 0) || IsAnimationCode20(player, 0)
            || IsAnimationCode28(player, 0))) {
        float now = player->mScene->GetLiveTime();
        float speed = mUnk78;
        mUnk78 = (player->mFloat728 + player->mFloat724) * 0.5f;
        cChooseTarget target(player);
        fn_802977FC(this, player, &target, 1, -1.0f, 0, 0, 0);
        mUnk78 = speed;
        float needed = target.mPlanTime;
        float left = mUnk74 - now;
        float spare = left - needed;
        mUnk70 = now + spare;
    }
}

// Keeps a fallback animation for active transition codes, or tries a new movement selection.
int cGoalMovement::SelectMovementForCurrentAnimation(cPlayer* player) {
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0) &&
        !IsAnimationCode20To27(player, 0)) {
        if (SelectSpecialMovement(player))
            return 2;
    } else {
        SetFallbackMovementAnimation(player);
    }
    return 1;
}

// Runs the movement evaluation used when the selected request mode is 64.
int cGoalMovement::UpdateMode64(cPlayer* player) {
    return EvaluateMode64(player);
}

// Uses the requested run-speed scale when present, otherwise calculates the movement speed.
float cGoalMovement::GetMovementSpeed(cPlayer* player, cChooseTarget* target) {
    float speed = -1.0f;
    if (mUseUnk80)
        speed = player->GetScaledRunSpeed(mUnk80);
    else
        speed = CalculateMovementSpeed(player, target, -1, 0);
    return speed;
}

// The speed to move at, kept between the player's run rate and their fastest. A speed below 0 asks
// for the one worked out for the goal.
float cGoalMovement::LimitSpeed(cPlayer* player, float speed, cChooseTarget* target) {
    if (speed < 0.0f)
        speed = GetMovementSpeed(player, target);
    float slowest = player->GetRunRate(0);
    float fastest = player->mFloat72C;
    if (mUnk7C > 0.0f)
        fastest = mUnk7C;
    if (mUnk4C != 2 && mUnk4C != 4 && mUnk78 > 0.0f)
        slowest = mUnk78;
    if (mUnkFlag17) {
        if (!mUseUnk7C && !target)
            fastest *= 1.15f;
    }
    float result = CLAMP(speed, slowest, fastest);
    if (mUnk4C == 64) {
        float blend = player->GetTuningBlend(74);
        const float least = 0.5f;
        const float most = 1.5f;
        float factor = Interpolate(least, blend, most);
        result *= factor;
    }
    return result;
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

// Chooses a fallback animation from the player's slot and recorded base.
void cGoalMovement::SetFallbackMovementAnimation(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    if (player->mSlot == 9) {
        if (player->cPlayerPart58C::mInt30 == -1)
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
    case 2:
        animation = 0x58A2B20F;
        break;
    case 4: {
        animation = 0x12A7B064;
        cCatchGoal* goal = mGoal->mAction->GetCatch();
        if (goal && goal->IsWaitOver())
            animation = 0xEF34393E;
        break;
    }
    case 8:
        if (kind == 0xC96D745B || kind == 0x7133B4CB || kind == 0x8EF65025)
            animation = 0xEA68D008;
        else if (kind == 0x3453C76B || kind == 0x44D39191)
            animation = 0x2D9F492A;
        else
            animation = 0x67A49CBA;
        break;
    case 16:
    case 32:
        if (kind == 0xC96D745B || kind == 0x7133B4CB || kind == 0x8EF65025)
            animation = 0xEA68D008;
        else if (kind == 0xA713FF5B || kind == 0xCA0C5FC1)
            animation = 0x67A49CBA;
        else
            animation = 0x2D9F492A;
        break;
    case 64:
        animation = 0x6A939117;
        break;
    case 1:
    case 128:
        animation = 0;
        break;
    }
    return animation;
}

// Lists the animation ids for a movement mode in the order used by the chooser.
int cGoalMovement::GetCandidateAnimationIds(int mode, unsigned int* animationIds) {
    int count = 0;
    switch (mode) {
    case 1:
        AddCandidateAnimationId(animationIds, 0xEA68D008, &count);
        AddCandidateAnimationId(animationIds, 0x0E42832C, &count);
        break;
    case 2:
        AddCandidateAnimationId(animationIds, 0x58A2B20F, &count);
        break;
    case 4:
        AddCandidateAnimationId(animationIds, 0x12A7B064, &count);
        break;
    case 8:
        AddCandidateAnimationId(animationIds, 0x67A49CBA, &count);
        break;
    case 16:
    case 32:
        AddCandidateAnimationId(animationIds, 0x2D9F492A, &count);
        break;
    case 64:
        break;
    }
    return count;
}

// Keeps the candidate count in step with the animation ids written for the chooser.
void cGoalMovement::AddCandidateAnimationId(unsigned int* animationIds, unsigned int animationId, int* count) {
    animationIds[(*count)++] = animationId;
}

// Reads the selected destination, including the alternate target when active.
COORD3 cGoalMovement::GetMovementDestination() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk164;
    }
    return mDestination;
}

// Distinguishes a direction supplied with the request from the alternate direction choice.
int cGoalMovement::HasMovementDirection() {
    if (mUnk4C == 2 || mUnk4C == 4)
        return mHasDirection;
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mHasAlternateDirection;
    }
    return mHasDirection;
}

// Uses the requested direction for modes 2 and 4, even when the alternate target is active.
COORD3 cGoalMovement::GetMovementDirection() {
    if (mUnk4C == 2 || mUnk4C == 4)
        return mDirection;
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk170;
    }
    return mDirection;
}

// Supplies the allowance used to choose movement for the active target.
int cGoalMovement::GetMovementAllowance() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk17C;
    }
    return mUnk40;
}

// Supplies the setup choice used for the active target.
int cGoalMovement::GetMovementSetup() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk180;
    }
    return mUnk38;
}

// Clears a pending alternate move so the request can be evaluated again.
int cGoalMovement::ClearAlternateMovement() {
    if (mAlternateMovement) {
        mAlternateMovement = 0;
        mUnk0C = 0;
        mUnk4C = 0;
        mUnk158 = 0.0f;
        ++mUnk160;
        return 1;
    }
    return 0;
}

// Uses selection status 2 when there is no pending alternate move to clear.
int cGoalMovement::ClearAlternateMovementForSelection() {
    if (mAlternateMovement) {
        mAlternateMovement = 0;
        mUnk0C = 0;
        mUnk4C = 0;
        mUnk158 = 0.0f;
        ++mUnk160;
        return 1;
    }
    return 2;
}

// Starts the kind-0 payload with no selection or animation stage carried over.
void cActionGoal0::Reset() {
    mEvent = 9;
    mUnk48 = 0;
    mUnk4C = 0;
}

// Swings the bat (0), or checks the swing: 1 plays the check over the swing first, 2 goes straight
// to bringing the bat back.
int cActionGoal0::Update(cPlayer* player) {
    cAnimationNode* node = player->mNodes618[0];
    switch (mUnk48) {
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
void cActionGoal0::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                  COORD3* points, int* selection, int pointCount) {
    if (event == 1)
        event = mEvent;
    int blended = 0;
    unsigned int key = GetEventKey(event, &blended);
    int flags = 0;
    if (blended)
        flags = 4;
    if (mUnk48 == 0)
        target->SetKind(0x53CFCF84);
    float left = 0.0f;
    player->mNodes618[0]->PlayAhead(target, 0x53CFCF84, key, &left, flags | 2);
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
    FillPoints(target, pointCount, selection, points);
}

// The animation event behind an event number, as this goal plays it, and whether it is to be
// looked for with the animations blended.
unsigned int cActionGoal0::GetEventKey(int event, int* blended) {
    unsigned int key = 0;
    *blended = 0;
    switch (event) {
    case 2:
        key = lbl_806242B4;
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
void cActionGoal13::Reset() {
    mUnk48 = 0;
    mEvent = 2;
    mUnk60 = 0;
    mUnk64 = 0;
    mOtherPlayer = 0;
    mUnk50 = gZeroCoord3;
    mUnk68 = 0;
    mUnk6C = 0;
}

// Keeps an alternate player and saves its movement destination when available.
cActionGoal13* cActionGoal13::SetAlternatePlayer(cPlayer* player, int enabled) {
    mUnk48 = enabled;
    mOtherPlayer = player;
    cPlayerAction* action = player->mActions;
    if (action && action->GetGoal()->mHasDestination)
        mUnk50 = action->GetGoal()->GetDestination();
    return this;
}

// Sets the point on the ground to run to.
cActionGoal13* cActionGoal13::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    return this;
}

// Uses the shared direction setter for this action payload.
cActionGoal13* cActionGoal13::SetDirection(COORD3 direction) {
    cMovementRequest::SetDirection(direction);
    return this;
}

// Runs with the other player, eyes on them. Done when the other player is taken off the field.
int cActionGoal13::Update(cPlayer* player) {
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
        if (mUnk48 && !mUnk60) {
            result = UpdateWithAlternateMovement(player, mOtherPlayer);
        } else {
            result = fn_80299100(this, player, mOtherPlayer);
            mUnk60 = 0;
        }
    }
    return result;
}

// Runs the alternate update using the movements of both players.
int cActionGoal13::UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer) {
    return EvaluateAlternateMovement(player, otherPlayer);
}

// Supplies the default movement points and clears the skipped-selection flag.
void cActionGoal13::SelectMovement(cPlayer*, cChooseTarget* target, int, float, COORD3* points,
                                   int* selection, int pointCount) {
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 0;
}

// Compares alternate movement for the same player within the ground-plane tolerance.
bool cActionGoal13::HasSameAlternateMovement(const cActionGoal13* other) const {
    if (other && (other->mUnk48 == mUnk48 || mUnk64) &&
        other->mOtherPlayer && other->mOtherPlayer == mOtherPlayer) {
        return FlatLengthSquared(Subtract(mUnk50, other->GetAlternateDestination())) <= 14400.0f;
    }
    return false;
}

// Starts a kind-7 action without a movement choice.
void cActionGoal7::Reset() {
    mEvent = 0;
}

// Puts the player at the destination at once, facing the direction when there is one.
int cActionGoal7::Update(cPlayer* player) {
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
void cActionGoal7::SelectMovement(cPlayer* player, cChooseTarget* target, int, float,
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
bool cActionGoal7::HasSameGoal(const cActionGoal7& other) {
    return FlatLengthSquared(Subtract(other.GetDestination(), GetDestination())) < 576.0f;
}

// Stops everything the player is playing, moves them there and has them look straight ahead. In
// scene mode 7 the pitcher is put on the ground at that spot, so that they stand on the mound.
void PlacePlayer(cPlayer* player, const COORD3& position, const float* heading) {
    cAnimationNode** nodes = player->mNodes618;
    nodes[2]->SetState(0, false, 0);
    nodes[1]->SetState(0, false, 0);
    cAnimationNode* node = player->mNodes618[0];
    node->StartState(0.0f, GetStandAnimation(player), 0);
    player->mRecord734.SetValue(kValue01, 0.0f);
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
        player->Unk80244858(*heading);
    }
    player->ClientSlot13();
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
