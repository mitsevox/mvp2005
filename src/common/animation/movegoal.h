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
    bool HasFlag18() const { return (mFlags & 0x40000) != 0; }
    cMoveGoal* SetDestination(COORD3 destination);
    cMoveGoal* SetBase(int base);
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
    void SetFlags13And14() { mFlags |= 0x6000; }
    void SetUnk70(float value);
    void SetUnk70WithFlag19(float value);
    cMoveGoal* SetUnk78(cPlayer* player);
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
    char mPad54[0x1C];       // 0x54..0x6F: remaining movement state
    float mUnk70;            // 0x70: positive value supplied by fielding routines
    float mUnk74;            // 0x74: value propagated to the embedded movement request
    cPlayer* mUnk78;         // 0x78: the player a fielder moves with, full role unresolved
    char mPad7C[0x2C];       // 0x7C..0xA7: remaining movement state
    unsigned int mFlags;     // 0xA8: movement switches
};

#endif
