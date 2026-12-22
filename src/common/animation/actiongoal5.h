#ifndef ACTIONGOAL5_H
#define ACTIONGOAL5_H

#include "common/animation/movementgoal.h"

class cPlayer;

// The throws a fielder has, by the animation that plays them. The names of the first two are EA's,
// from a debug line of the fielders' code; the numbers left out are only known by their animations.
enum eThrowStyle {
    ANIM_THROW_NONE,
    ANIM_THROW_UNKNOWN,
    ANIM_THROW_PIVOT_JUMP = 23, // over a runner who slides at the fielder turning a double play
    ANIM_THROW_JUMP = 24,       // the other jump over a runner
    ANIM_THROW_TAKEN_DOWN = 25  // the runner gets there first and takes the thrower down
};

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
    int GetThrowDifficulty(cPlayer* player);
    float GetThrowSpeed();
    int GetThrowDifficultyForPlayer(cPlayer* player);
    // The throw asked for, an eThrowStyle.
    int GetAnimation() const { return mAnimation; }
    int GetUnk54() const { return mUnk54; }

private:
    void SetPlayRate(cPlayer* player);
    int PlayThrow(cPlayer* player, unsigned int animation);
    int UpdateAnimationC331A6BF(cPlayer* player);
    float GetThrowHeading(cPlayer* player, COORD3 destination, cChooseTarget* target, int planned);
    unsigned int GetThrowAnimation(int style);
    void SetThrowValues(cPlayer* player, cChooseTarget* target, int planned);
    unsigned int GetEventKey(int event);
    void ReadThrow(float* speed, int* difficulty);

    int mAnimation;         // 0x48: an eThrowStyle
    cPlayer* mReceiver;     // 0x4C: who the ball goes to, 0 for a throw to a point
    cPlayer* mRunner;       // 0x50: the runner a throw jumps over
    unsigned int mUnk54;    // 0x54: ReleaseBall rolls for the double play injury at 2
    float mStartTime;       // 0x58: when the throw was asked for, in seconds
    float mStartHeading;    // 0x5C: the way the thrower faced before it
    int mUnk60;             // 0x60: word cleared when the action is prepared
};

#endif
