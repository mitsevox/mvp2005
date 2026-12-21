// Stores movement choices for the animation goal built at action +0x18. The file name and
// file edges are provisional. These routines sit together after the goal setup at 0x8028B13C.
#include "common/animation/movegoal.h"

// Copies a destination onto the field plane for later movement selection.
cMoveGoal* cMoveGoal::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    mDestination = destination;
    mHasDestination = 1;
    return this;
}

// Uses the selected base as the goal's destination.
cMoveGoal* cMoveGoal::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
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

// Enables the option the runner sets when building this movement goal.
void cMoveGoal::EnableFlag26() {
    mFlags |= 0x04000000;
}

// Enables the runner's second movement option without clearing the other switches.
void cMoveGoal::EnableFlag15() {
    mFlags |= 0x00008000;
}

// Records a positive fielding value and enables its use, or clears that enable bit.
void cMoveGoal::SetUnk70(float value) {
    if (value > 0.0f) {
        mUnk70 = value;
        mFlags |= 0x00100000;
    } else {
        mFlags &= ~0x00100000;
    }
}

// Records the same positive fielding value and enables it with the alternate option.
void cMoveGoal::SetUnk70WithFlag19(float value) {
    if (value > 0.0f) {
        mUnk70 = value;
        mFlags |= 0x00180000;
    } else {
        mFlags &= ~0x00100000;
    }
}

// Carries the fielding task's word into movement mode 20.
cMoveGoal* cMoveGoal::SetUnk78(cPlayer* player) {
    mUnk78 = player;
    return this;
}

// Supplies the same motion override to both this goal and the embedded movement request.
cMoveGoal* cMoveGoal::SetUnk74(float value) {
    mFlags |= 0x20000000;
    mUnk74 = value;
    mMovement->SetUnk80(value);
    return this;
}
