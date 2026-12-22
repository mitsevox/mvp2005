#ifndef USERPICKUPBALLGOAL_H
#define USERPICKUPBALLGOAL_H

#include "common/animation/movementgoal.h"

class cPlayer;
class cAnimationNode;
class cBallActor;

// The fielding action's pickup request. In progress: the retail pickup source
// path and action kind 14 identify the family; fields come from the used offsets.
class cUserPickupBallGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    cUserPickupBallGoal* SetHeading(const COORD3& direction);
    cUserPickupBallGoal* SetRunSpeedScale(float scale);
    void SetUnk60(int value);
    int GetUnk60() const { return mUnk60; }
    cUserPickupBallGoal* SetFlag23(int enabled);
    int GetPickupGroup(const cAnimationNode* node);
    bool IsUnkCCZero();
    int GetRunupSelection(cPlayer* player, cBallActor* ball, bool mode3Or4,
                         bool option1, bool option2);
    void UpdateTimers();
    float GetRunSpeed(cPlayer* player);
    bool CopyOverrides(const cUserPickupBallGoal* other);
    float GetPickupDelay(const cPlayer* player);
    int GetUnk48() const { return mUnk48; }
    float GetPickupTime() const { return mPickupTime; }

private:
    int SelectRunup(cPlayer* player, cBallActor* ball, bool mode3Or4,
                    bool option1, bool option2);

    int mUnk48;                 // 0x48: 12 has the runners wait for a longer pickup
    char mPad4C[8];             // 0x4C: other pickup data
    float mPickupTime;          // 0x54: the play time the ball is picked up at
    char mPad58[8];             // 0x58: other pickup data
    int mUnk60;                 // 0x60: mode that disables reuse when set to 1
    char mPad64[4];             // 0x64: other selection state
    float mRunSpeedScale;       // 0x68: scale supplied to the player run-speed query
    float mHeading;             // 0x6C: heading override in radians
    char mPad70[4];             // 0x70: other pickup state
    float mTimer74;             // 0x74: time remaining in seconds
    char mPad78[0x10];          // 0x78: other pickup timing data
    float mTimer88;             // 0x88: interval remaining in seconds
    char mPad8C[0x40];          // 0x8C: other pickup state
    int mUnkCC;                 // 0xCC: index checked while choosing a pickup
    // 0xD0: pickup switches. Unnamed bits are unused by these routines.
    unsigned int mHasRunSpeedScale : 1;
    unsigned int mHasHeading : 1;
    unsigned int : 6;
    unsigned int mFlag23 : 1;
    unsigned int mFlag22 : 1;
    unsigned int : 22;
};

#endif
