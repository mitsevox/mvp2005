// Movement goals share the layout set by the retail action initializer at 0x8027A84C.
// The grouping and original file edges in animation_all are provisional.
#include "common/animation/movementgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"

extern "C" bool fn_80381E9C(cPlayerNode618*, unsigned int, bool, unsigned int);

extern "C" void fn_8027AC90(cMovementRequest*, cChooseTarget*, int, int*, COORD3*);

extern "C" cPlayer* GetMovementRequestOwner(cMovementRequest* request);
extern "C" void fn_8027AFA8(cMovementRequest* request, cScene* scene, cPlayer* player, int type);
extern "C" bool fn_8028F610(cGoalMovement* request, cPlayer* player);
extern "C" void fn_802977FC(cGoalMovement* request, cPlayer* player, cChooseTarget* target,
                            int kind, COORD3* points, int* selection, int pointCount, float time);
extern "C" bool fn_802987C8(cGoalMovement* request, cGoalMovement* other, cPlayer* player, cChooseTarget* target);

// Returns the action after the owning action, when there is one.
cPlayerAction* cMovementRequest::GetNextAction()
{
    if (mAction != 0)
        return mAction->mNext;
    return 0;
}

// Supplies the field position for a base.
extern "C" COORD3 GetMovementBasePoint(cMovementRequest*, int base)
{
    COORD3 point = GetBasePosition(base);
    return point;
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

// Follows the previous links to the start of the action list.
cPlayerAction* FindActionListHead(cPlayerAction* action, int)
{
    while (action->mPrev != 0)
        action = action->mPrev;
    return action;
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

// Clears the base target and options when an action starts using movement kind 4.
void cMovementGoal4::Reset() {
    mKind = 2;
    mBase = -1;
    mFlag13 = mHasUnk54 = mUseUnk4C = 0;
    mUnk5C = -1.0f;
}

// Sets the movement point on the field plane in both requests.
cMovementGoal4* cMovementGoal4::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    mDestination = destination;
    mHasDestination = 1;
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

// Enables the same movement option on the action payload and its inner goal.
void cMovementGoal4::EnableFlag13() {
    mMovement->mFlag13 = mFlag13 = 1;
}

// Supplies the same direction projected onto the field plane to both requests.
cMovementGoal4* cMovementGoal4::SetDirection(COORD3 direction) {
    direction.y = 0.0f;
    fn_8027A898(this, direction);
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
    cGoalMovement* movement = mMovement;
    movement->SetUnk74(value);
    movement->mUnk78 = GetMovementRequestOwner(this)->mFloat724;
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
void cMovementGoal4::Update(cPlayer* player) {
    mMovement->mUnk38 = mUnk38;
    mMovement->mUnk34 = mUnk34;
    mMovement->mUnk40 = mUnk40;
    if ((unsigned int)player->mSlot < 9) {
        fn_8027AFA8(this, player->mScene, player, 0);
    }
    mMovement->Update(player);
    mUnk0C = mMovement->mUnk0C;
}

// Selects a movement for the animation target unless the owning action skips selection.
void cMovementGoal4::SelectMovement(cPlayer* player, cChooseTarget* target, int kind,
                                    COORD3* points, int* selection, int pointCount, float time) {
    if (mAction->mSkip) {
        target->mUnkD8 = 1;
    } else {
        if (kind == 1) {
            kind = mKind;
        }
        mMovement->mUnk38 = mUnk38;
        mMovement->mUnk34 = mUnk34;
        mMovement->mUnk40 = mUnk40;
        fn_802977FC(mMovement, player, target, kind, points, selection, pointCount, time);
    }
}

// Compares what the two actions request from the inner movement goal.
bool cMovementGoal4::HasSameMovement(const cMovementGoal4& other, cPlayer* player, cChooseTarget* target) {
    return fn_802987C8(mMovement, other.mMovement, player, target);
}

// Initializes the inner movement selection and its optional values for a new animation action.
void cGoalMovement::Reset() {
    mFlag13 = mUnkFlags14 = mUseUnk80 = mUseUnk74 = 0;
    mUnkMode = -1;
    mAlternateMovement = mSuppressAlternateMovement = 0;
    mUnk7C = -1.0f;
    mUnk184 = 0.0f;
    mUnk188 = 1.0f;
    mKind = 2;
    mUnk4C = 0;
    mUnk50 = -1;
    mBase = -1;
    mUnk158 = 0.0f;
    mUnk15C = 0.0f;
    mUnk88 = 0.0f;
    mUnk70 = -1.0f;
    mUnk84 = -1.0f;
    mUnk78 = -1.0f;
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
    mDestination = destination;
    mHasDestination = 1;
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
    fn_8027A898(this, direction);
    return this;
}

// Enables a positive motion override. A nonpositive value restores ordinary selection.
void cGoalMovement::SetUnk74(float value) {
    if (value > 0.0f) {
        mUnk74 = value;
        mUseUnk74 = 1;
    } else {
        mUseUnk74 = 0;
    }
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
        cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
        if (node && node->mKindId == 0x998C3D11) {
            return true;
        }
    }
    return false;
}

// Evaluates the inner movement request against the current player.
int cGoalMovement::Update(cPlayer* player) {
    return SelectMovementForPlayer(player);
}

// Runs the movement evaluation used when the selected request mode is 64.
int cGoalMovement::UpdateMode64(cPlayer* player) {
    return EvaluateMode64(player);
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
    mKind = 9;
    mUnk48 = 0;
    mUnk4C = 0;
}

// Clears the common kind and this payload's update state.
void cActionGoal3::Reset()
{
    mKind = 0;
    mUnk48 = 0;
}

// Allows the next update to apply its animation selection.
void cActionGoal11::Reset()
{
    mStarted = 0;
}

// Selects the animation the goal plays.
void cActionGoal11::SetAnimation(unsigned int animation)
{
    mAnimation = animation;
}

// Clears the state inherited from a previous movement comparison.
void cActionGoal13::Reset() {
    mUnk48 = 0;
    mKind = 2;
    mUnk60 = 0;
    mUnk64 = 0;
    mOtherPlayer = 0;
    mUnk50 = gZeroCoord3;
    mUnk68 = 0;
    mUnk6C = 0;
}

// Supplies the default movement points and clears the skipped-selection flag.
void cActionGoal13::SelectMovement(cPlayer*, cChooseTarget* target, int, COORD3* points,
                                   int* selection, int pointCount, float) {
    fn_8027AC90(this, target, pointCount, selection, points);
    target->mUnkD8 = 0;
}

// Keeps an alternate player and saves its movement destination when available.
cActionGoal13* cActionGoal13::SetAlternatePlayer(cPlayer* player, int enabled) {
    mUnk48 = enabled;
    mOtherPlayer = player;
    cPlayerAction* action = player->mActions;
    if (action && fn_8027C67C(action)->mHasDestination)
        mUnk50 = fn_8027C67C(action)->mDestination;
    return this;
}

// Uses the shared direction setter for this action payload.
cActionGoal13* cActionGoal13::SetDirection(COORD3 direction) {
    fn_8027A898(this, direction);
    return this;
}

// Runs the alternate update using the movements of both players.
int cActionGoal13::UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer) {
    return EvaluateAlternateMovement(player, otherPlayer);
}

// Compares alternate movement for the same player within the ground-plane tolerance.
bool cActionGoal13::HasSameAlternateMovement(const cActionGoal13* other) const {
    if (other && (other->mUnk48 == mUnk48 || mUnk64) &&
        other->mOtherPlayer && other->mOtherPlayer == mOtherPlayer) {
        COORD3 destination = other->mUnk50;
        return FlatLengthSquared(Subtract(mUnk50, destination)) <= 14400.0f;
    }
    return false;
}

// Starts a kind-7 action without a movement choice.
void cActionGoal7::Reset() {
    mKind = 0;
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

// Chooses a fallback animation from the player's slot and recorded base.
void cGoalMovement::SetFallbackMovementAnimation(cPlayer* player) {
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (player->mSlot == 9) {
        if (player->cPlayerPart58C::mInt30 == -1)
            fn_80381E9C(node, 0x94C34DBD, false, 0);
        else
            fn_80381E9C(node, 0x0E42832C, false, 0);
    } else {
        fn_80381E9C(node, 0xEA68D008, false, 0);
    }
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

// Gets the player that owns this movement request.
extern "C" cPlayer* GetMovementRequestOwner(cMovementRequest* request)
{
    return request->mAction->mOwner;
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

// Tests for the batter animation kind recognized by the swing state.
int IsBatterAnimationKind(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    return node->mKindId == 0x94C34DBD;
}
