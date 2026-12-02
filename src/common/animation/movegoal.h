// An animation goal used by both runners and fielders. In progress: the action dispatcher
// builds it inside action +0x18; the original class name and full layout are unresolved.
#ifndef MOVEGOAL_H
#define MOVEGOAL_H

#include "realcore/realmath.h"

class cPlayer;
class cScene;
class cGoalMovement;

class cMoveGoal {
public:
    cMoveGoal* SetDestination(COORD3 destination);
    cMoveGoal* SetMode(int mode);
    cMoveGoal* SetRunningMode(int mode);
    cMoveGoal* SetMode17();
    cMoveGoal* SetMode9();
    cMoveGoal* SetMode4();
    cMoveGoal* SetMode2();
    cMoveGoal* SetMode22();
    cMoveGoal* SetMode23();
    cMoveGoal* SetMode1();
    cMoveGoal* SetMode3();
    void EnableFlag26();
    void EnableFlag15();
    void SetUnk70(float value);
    void SetUnk70WithFlag19(float value);
    cMoveGoal* SetUnk78(int value);
    cMoveGoal* SetUnk74(float value);
    void RollReach(cPlayer* player, cScene* scene);
    unsigned int GetEventType(int mode);
    bool NeedsMovementAnimation(cPlayer* player);

private:
    char mPad00[4];          // 0x00: preceding movement state
    cGoalMovement* mMovement; // 0x04: movement request embedded in the action
    char mPad08[8];          // 0x08..0x0F: preceding movement state
    COORD3 mDestination;     // 0x10: goal position projected onto the field plane
    char mPad1C[0xC];        // 0x1C..0x27: other movement state
    int mHasDestination;     // 0x28: the caller has supplied a destination
    char mPad2C[0x20];       // 0x2C..0x4B: remaining movement state
    int mMode;               // 0x4C: mode used to select a movement path
    char mPad50[0x20];       // 0x50..0x6F: remaining movement state
    float mUnk70;            // 0x70: positive value supplied by fielding routines
    float mUnk74;            // 0x74: value propagated to the embedded movement request
    int mUnk78;              // 0x78: value supplied by a fielding task, full role unresolved
    char mPad7C[0x2C];       // 0x7C..0xA7: remaining movement state
    unsigned int mFlags;     // 0xA8: movement switches
};

#endif
