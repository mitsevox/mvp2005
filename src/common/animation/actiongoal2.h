#ifndef ACTIONGOAL2_H
#define ACTIONGOAL2_H

#include "common/animation/movementgoal.h"

// The goal payload selected by action kind 2. In progress: the original type name
// is unresolved, and only the fields used by the setup and comparison are modeled.
class cActionGoalUnk2 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cActionGoalUnk2& other);
    void SetUnk50(int value);
    void Unk80287E0C(int value, const COORD3& point);
    bool IsUnk4CSet() const { return mUnk4C == 1; }

private:

    float GetFacing(cPlayer* player);
    unsigned int GetAnimation(cPlayer* player, int pose);
    unsigned int GetTurnAnimation(cPlayer*, int pose);
    int GetPose() const;
    COORD3 GetPoint() const;
    float GetTurnTolerance() const;

    int mKey;             // 0x48: which pose to stand in, by number; 0 after reset
    int mUnk4C;           // 0x4C: -1 when the goal is prepared, 1 while the player turns, then 0
    int mUnk50;           // 0x50: value supplied by fielding setup, initially -1
    COORD3 mPoint;        // 0x54: point supplied by fielding setup
    int mHasPoint;        // 0x60: records whether a point has been supplied
    int mUnk64;           // 0x64: state cleared when the action is prepared
};

// Sets the kind-2 goal's animation key and returns the updated goal.
extern "C" cActionGoalUnk2* fn_80287DB8(cActionGoalUnk2* goal, unsigned int key);

#endif
