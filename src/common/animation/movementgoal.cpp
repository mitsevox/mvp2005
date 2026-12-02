// The movement payload selected by action kind 4 and the inner movement request it updates.
// The retail action initializer connects them at 0x8027A888. The source file name and edges are provisional.
#include "common/animation/movementgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"

extern "C" void fn_8027A898(cMovementRequest* request, COORD3 direction);
extern "C" cPlayer* fn_8027A90C(cMovementRequest* request);
extern "C" COORD3 fn_8027AF54(cMovementRequest* request, int base);
extern "C" void fn_8027AFA8(cMovementRequest* request, cScene* scene, cPlayer* player, int type);
extern "C" bool fn_8028F610(cGoalMovement* request, cPlayer* player);
extern "C" void fn_80290D3C(cGoalMovement* request, cPlayer* player);
extern "C" void fn_802977FC(cGoalMovement* request, cPlayer* player, cChooseTarget* target,
                            int kind, COORD3* points, int* selection, int pointCount, float time);
extern "C" bool fn_802987C8(cGoalMovement* request, cGoalMovement* other, cPlayer* player, cChooseTarget* target);

// Clears the base target and options when an action starts using movement kind 4.
void cMovementGoal4::Reset() {
    mKind = 2;
    mBase = -1;
    mHasUnk54 = mUseUnk4C = mFlag13 = 0;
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
    COORD3 destination = fn_8027AF54(this, base);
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
    movement->mUnk78 = fn_8027A90C(this)->mFloat724;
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
    mUnkFlags8 = 0;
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
    mUnkFlags10 = 0;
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
    COORD3 destination = fn_8027AF54(this, base);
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
    cPlayer* player = fn_8027A90C(this);
    if (player) {
        cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
        if (node && node->mKindId == 0x998C3D11) {
            return true;
        }
    }
    return false;
}

// Evaluates the inner movement request against the current player.
void cGoalMovement::Update(cPlayer* player) {
    fn_80290D3C(this, player);
}
