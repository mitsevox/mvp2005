#ifndef ACTIONGOAL5_H
#define ACTIONGOAL5_H

#include "common/animation/movementgoal.h"

class cPlayer;

// Fielding's action kind 5 payload. In progress: the original class name and
// layout outside these stores remain unresolved.
class cActionGoalUnk5 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cActionGoalUnk5* other);
    cActionGoalUnk5* SetDestination(COORD3 destination);
    void SetTargetPlayer(cPlayer* player);
    cActionGoalUnk5* SelectAnimation(int animation);
    void SetUnk60(int value) { mUnk60 = value; }
    int GetSelection(cPlayer* player);
    float GetSelectionTime();
    int GetSelectionForPlayer(cPlayer* player);
    // The throwing animation asked for; 23 and 24 are throws over a runner who slides at the
    // thrower.
    int GetAnimation() const { return mAnimation; }
    int GetUnk54() const { return mUnk54; }

private:
    int UpdateAnimationC331A6BF(cPlayer* player);
    unsigned int GetEventKey(int event);
    void ReadSelection(float* time, int* selection);

    int mAnimation;         // 0x48: requested animation selector
    int mUnk4C;             // 0x4C: word cleared when the action is prepared
    cPlayer* mTargetPlayer; // 0x50: other player used in selector 23 or 24
    unsigned int mUnk54;    // 0x54: 2 on the second throw of a double play; cleared on preparation
    char mPad58[8];         // 0x58: other action state
    int mUnk60;             // 0x60: word cleared when the action is prepared
};

#endif
