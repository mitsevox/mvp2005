#ifndef ACTIONGOAL2_H
#define ACTIONGOAL2_H

#include "common/animation/movementgoal.h"

// How a player stands. Those with a number for a name are not worked out.
enum eStandPose {
    kPoseUnset,             // picked by the player's place on the field
    kPoseStand,
    kPoseStandOutfield,     // the same animation, for the outfielders
    kPoseReady,             // set for the pitch
    kPoseReadyOutfield,
    kPoseRest,              // once the play is over
    kPose6,
    kPoseHoldGlove,         // at a base, with the glove held out for a throw
    kPoseMound,
    kPoseBat,
    kPoseRunner,
    kPoseRunnerBack,        // facing the base before
    kPoseCatcherStand,
    kPoseCatcherCrouch,
    kUmpirePoseCrouch,      // bent over the plate for the pitch
    kUmpirePoseStand
};

// The goal payload selected by action kind 2. In progress: the original type name
// is unresolved, and only the fields used by the setup and comparison are modeled.
class cActionGoalUnk2 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cActionGoalUnk2& other);
    cActionGoalUnk2* SetPose(int pose);
    void SetBase(int base);
    void SetBasePoint(int base, const COORD3& point);
    bool IsTurning() const { return mTurning == 1; }
    bool IsHoldingGlove() const { return mPose == kPoseHoldGlove; }

private:
    void StandInPose(cPlayer* player);
    void TurnToFacing(cPlayer* player);
    float GetFacing(cPlayer* player);
    unsigned int GetAnimation(cPlayer* player, int pose);
    unsigned int GetTurnAnimation(cPlayer*, int pose);
    int GetPose() const;
    COORD3 GetPoint() const;
    float GetTurnTolerance() const;

    int mPose;            // 0x48: an eStandPose
    int mTurning;         // 0x4C: -1 when the goal is prepared, 1 while the player turns, then 0
    int mBase;            // 0x50: the base a fielder holds the glove to, -1 when none was given
    COORD3 mPoint;        // 0x54: the point to hold it to in place of the base
    int mHasPoint;        // 0x60: whether the point was given
    int mTurnStarted;     // 0x64: whether the turn's animation is playing
};

#endif
