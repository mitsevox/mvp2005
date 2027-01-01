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

// Action kind 5: a fielder throws the ball. In progress.
class cThrowGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cThrowGoal* other);
    cThrowGoal* SetDestination(COORD3 destination);
    void SetTargetPlayer(cPlayer* player);
    cThrowGoal* SelectAnimation(int animation);
    void SetPlaysOnlyAnimation(int value) { mPlaysOnlyAnimation = value; }
    int GetThrowDifficulty(cPlayer* player);
    float GetThrowSpeed();
    int GetThrowDifficultyForPlayer(cPlayer* player);
    // The throw asked for, an eThrowStyle.
    int GetAnimation() const { return mAnimation; }
    int GetInjuryKind() const { return mInjuryKind; }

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
    unsigned int mInjuryKind; // 0x54: at 2 ReleaseBall rolls for the double play injury
    float mStartTime;       // 0x58: when the throw was asked for, in seconds
    float mStartHeading;    // 0x5C: the way the thrower faced before it
    int mPlaysOnlyAnimation; // 0x60: 1 for the animation of a throw with no target
};

#endif
