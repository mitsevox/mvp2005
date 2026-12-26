// Stores movement choices for the animation goal built at action +0x18. The file name and
// file edges are provisional. These routines sit together after the goal setup at 0x8028B13C.
#include "common/animation/movegoal.h"

// Clears what the last move left behind: no base, no speed and no mode picked yet (26).
void cMoveGoal::Reset() {
    mMode = 0;
    mEvent = 5;
    mFlag31 = 0;
    mFlag30 = 0;
    mHasSpeedScale = 0;
    mFlag28 = 0;
    mFlag27 = 0;
    mFlag26 = 0;
    mFlag25 = 0;
    mFlag24 = 0;
    mFlag23 = 0;
    mFlag22 = 0;
    mFlag21 = 0;
    mHasArrivalTime = 0;
    mUsesRunRate = 0;
    mFlag18 = 0;
    mFlag17 = 0;
    mFlag16 = 0;
    mFlag15 = 0;
    mFlag14 = 0;
    mRunRate = -1000.0f;
    mTurn = -1000.0f;
    mSelectedMode = 26;
    mRunnerToTag = 0;
    mBase = -1;
    mDistanceAhead = -1000.0f;
    mArrivalTime = -1.0f;
    mHasOffset = 0;
    mFlag13 = 0;
}

// Copies a destination onto the field plane for later movement selection.
cMoveGoal* cMoveGoal::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    return this;
}

// Uses the selected base as the goal's destination.
cMoveGoal* cMoveGoal::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
    return this;
}

// Sends the player to a side's dugout, or to a point when one is given.
cMoveGoal* cMoveGoal::SetDugoutDestination(int side, const COORD3* point) {
    if (point) {
        SetDestination(*point);
    } else {
        COORD3 dugout = GetMovementRequestOwner(this)->mScene->mStadium->GetDugoutEntrance(side);
        SetDestination(dugout);
    }
    return this;
}

// Enables the option the runner sets when building this movement goal.
cMoveGoal* cMoveGoal::EnableFlag26() {
    mFlag26 = 1;
    return this;
}

// Selects the movement mode supplied by the caller.
cMoveGoal* cMoveGoal::SetMode(int mode) {
    mMode = mode;
    return this;
}

// Chooses among the runner's modes 11 through 16, defaulting to 11.
cMoveGoal* cMoveGoal::SetRunningMode(int mode) {
    switch (mode) {
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        break;
    default:
        mode = 11;
        break;
    }
    return SetMode(mode);
}

// Selects movement mode 17 for the baserunning AI.
cMoveGoal* cMoveGoal::SetMode17() {
    return SetMode(17);
}

// Selects movement mode 9 for the baserunning AI.
cMoveGoal* cMoveGoal::SetMode9() {
    return SetMode(9);
}

// Selects movement mode 4 for the baserunning AI.
cMoveGoal* cMoveGoal::SetMode4() {
    return SetMode(4);
}

// Enables the runner's second movement option without clearing the other switches.
cMoveGoal* cMoveGoal::EnableFlag15() {
    mFlag15 = 1;
    return this;
}

// Selects movement mode 2 for the fielding AI.
cMoveGoal* cMoveGoal::SetMode2() {
    return SetMode(2);
}

// Selects movement mode 22 for the fielding AI.
cMoveGoal* cMoveGoal::SetMode22() {
    return SetMode(22);
}

// Selects movement mode 23 for the fielding AI.
cMoveGoal* cMoveGoal::SetMode23() {
    return SetMode(23);
}

// Selects movement mode 1 for the fielding AI.
cMoveGoal* cMoveGoal::SetMode1() {
    return SetMode(1);
}

// Selects movement mode 3 for the fielding AI.
cMoveGoal* cMoveGoal::SetMode3() {
    return SetMode(3);
}

// Has the player be there at a scene time. 0 or less leaves the time to the player.
void cMoveGoal::SetArrivalTime(float time) {
    if (time > 0.0f) {
        mArrivalTime = time;
        mHasArrivalTime = 1;
    } else {
        mHasArrivalTime = 0;
    }
}

// The same, but the player is never slower than in the run that the action asks for.
void cMoveGoal::SetArrivalTimeAtRunRate(float time) {
    if (time > 0.0f) {
        mArrivalTime = time;
        mHasArrivalTime = 1;
        mUsesRunRate = 1;
    } else {
        mHasArrivalTime = 0;
    }
}

// Names the runner that the fielder tags on the way.
cMoveGoal* cMoveGoal::SetRunnerToTag(cPlayer* player) {
    mRunnerToTag = player;
    return this;
}

// Sets what the player's running speed is multiplied by.
cMoveGoal* cMoveGoal::SetSpeedScale(float value) {
    mHasSpeedScale = 1;
    mSpeedScale = value;
    mMovement->SetSpeedScale(value);
    return this;
}
