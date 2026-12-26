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
    int IsFinished(cPlayer* player, cChooseTarget* target);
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
    void SetArrivalTime(float time);
    void SetArrivalTimeAtRunRate(float time);
    cMoveGoal* SetRunnerToTag(cPlayer* player);
    cPlayer* GetRunnerToTag() const { return mRunnerToTag; }
    cMoveGoal* SetSpeedScale(float value);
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
    void StartBaseDust(cPlayer* player, cTPScene* scene, float elapsed);
    void ShakeController(cPlayer* player, cTPScene* scene, float elapsed);
    bool CanStartAnimation(cPlayer* player);
    unsigned int GetAnimation(int mode, unsigned int animation);
    void MeasureWay(cPlayer* player, cChooseTarget* target, int);
    int IsCatcherAtPlate(cPlayer* catcher);

    int mSelectedMode;       // 0x48: resulting mode after reach selection
    int mMode;               // 0x4C: mode used to select a movement path
    int mBase;               // 0x50: base selected as the movement destination
    float mStartTime;        // 0x54: when the mode's animation started, in seconds
    char mPad58[4];          // 0x58: remaining movement state
    float mRunRate;          // 0x5C: how fast the player runs, -1000 until it is known
    float mTurn;             // 0x60: from the direction asked for to the way there, in radians
    float mDistanceAhead;    // 0x64: how far off the point is along the way the player faces
    float mMissSquared;      // 0x68: how far from it they would pass, running straight on, squared
    float mDistanceSquared;  // 0x6C: how far off the point is, squared
    float mArrivalTime;      // 0x70: the scene time to be there, used while mHasArrivalTime is set
    float mSpeedScale;       // 0x74: what the player's running speed is multiplied by
    cPlayer* mRunnerToTag;   // 0x78: the runner a fielder tags on the way, or 0
    // Where the last plan got to the point (mFlag30), kept so that later plans end there too.
    COORD3 mPlanPosition;    // 0x7C
    float mPlanHeading;      // 0x88
    float mPlanTime;         // 0x8C: when, in seconds
    // The shift that the last plan gave the mode's animation; see cChoiceFit.
    int mHasOffset;          // 0x90: cleared at reset
    COORD3 mOffset;          // 0x94
    float mOffsetStart;      // 0xA0
    float mOffsetEnd;        // 0xA4
    // 0xA8: movement switches, numbered from the low bit. Reset clears them all.
    unsigned int mFlag31 : 1;
    unsigned int mFlag30 : 1;
    unsigned int mHasSpeedScale : 1;
    unsigned int mFlag28 : 1;
    unsigned int mFlag27 : 1;
    unsigned int mFlag26 : 1;
    unsigned int mFlag25 : 1;
    unsigned int mFlag24 : 1;
    unsigned int mFlag23 : 1;
    unsigned int mFlag22 : 1;
    unsigned int mFlag21 : 1;
    unsigned int mHasArrivalTime : 1;
    unsigned int mUsesRunRate : 1;    // no slower than the run asked for, to be there in time
    unsigned int mFlag18 : 1;
    unsigned int mFlag17 : 1;
    unsigned int mFlag16 : 1;
    unsigned int mFlag15 : 1;
    unsigned int mFlag14 : 1;
    unsigned int mFlag13 : 1;
    unsigned int mUnkA8 : 13;
};

#endif
