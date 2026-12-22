// An animation goal used by both runners and fielders. In progress: the action dispatcher
// builds it inside action +0x18; the original class name and full layout are unresolved.
#ifndef MOVEGOAL_H
#define MOVEGOAL_H

#include "common/animation/movementgoal.h"

class cPlayer;
class cTPScene;
class cGoalMovement;
class cChooseTarget;

class cMoveGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cMoveGoal* other, cPlayer* player);
    int IsFinished(cPlayer* player);
    bool HasFlag18() const { return mFlag18; }
    cMoveGoal* SetDestination(COORD3 destination);
    cMoveGoal* SetBase(int base);
    cMoveGoal* SetDugoutDestination(int side, const COORD3* point);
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
    cMoveGoal* EnableFlag26();
    cMoveGoal* EnableFlag15();
    void SetFlags13And14() { mFlag14 = mFlag13 = 1; }
    void SetUnk70(float value);
    void SetUnk70WithFlag19(float value);
    cMoveGoal* SetUnk78(cPlayer* player);
    cPlayer* GetUnk78() const { return mUnk78; }
    cMoveGoal* SetUnk74(float value);
    void RollReach(cPlayer* player, cTPScene* scene);
    unsigned int GetEventType(int mode);
    bool NeedsMovementAnimation(cPlayer* player);
    int UpdateReachMovement(cPlayer* player, int preserveSelection);
    int GetMode() const { return mMode; }

private:
    void PrepareReachDestination(cPlayer* player);
    void ApplyReachMode(cPlayer* player, cChooseTarget* target);
    int ChooseReachModeFromFieldPosition(cPlayer* player);
    void PrepareMovementSelection(cPlayer* player, cChooseTarget* target);
    int AdjustReachMode(int mode, cPlayer* player, cChooseTarget* target);
    int mSelectedMode;       // 0x48: resulting mode after reach selection
    int mMode;               // 0x4C: mode used to select a movement path
    int mBase;               // 0x50: base selected as the movement destination
    char mPad54[8];          // 0x54: remaining movement state
    float mUnk5C;            // 0x5C: -1000 at reset
    float mUnk60;            // 0x60: -1000 at reset
    float mUnk64;            // 0x64: -1000 at reset
    char mPad68[8];          // 0x68: remaining movement state
    float mUnk70;            // 0x70: positive value supplied by fielding routines
    float mUnk74;            // 0x74: value propagated to the embedded movement request
    cPlayer* mUnk78;         // 0x78: the player a fielder moves with, full role unresolved
    char mPad7C[0x14];       // 0x7C: remaining movement state
    int mUnk90;              // 0x90: cleared at reset
    char mPad94[0x14];       // 0x94: remaining movement state
    // 0xA8: movement switches, numbered from the low bit. Reset clears them all.
    unsigned int mFlag31 : 1;
    unsigned int mFlag30 : 1;
    unsigned int mFlag29 : 1;
    unsigned int mFlag28 : 1;
    unsigned int mFlag27 : 1;
    unsigned int mFlag26 : 1;
    unsigned int mFlag25 : 1;
    unsigned int mFlag24 : 1;
    unsigned int mFlag23 : 1;
    unsigned int mFlag22 : 1;
    unsigned int mFlag21 : 1;
    unsigned int mFlag20 : 1;
    unsigned int mFlag19 : 1;
    unsigned int mFlag18 : 1;
    unsigned int mFlag17 : 1;
    unsigned int mFlag16 : 1;
    unsigned int mFlag15 : 1;
    unsigned int mFlag14 : 1;
    unsigned int mFlag13 : 1;
    unsigned int mUnkA8 : 13;
};

#endif
