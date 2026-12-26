// What the game events' records are filled in with before they are raised (gameevent.h). Provisional
// home: the code sits in the animation object, between the leave events and the registration.
#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"

// The names of the replays, in the order of ReplayReason (scriptmanager.h) from REPLAY_FULL_HIT on.
// Nothing reads this table.
const char* gReplayNames[] = {
    "FULL_PLAY",
    "PARTIAL_PLAY",
    "HIT_ISOLATION",
    "RBI",
    "MISEXECUTED_SWING",
    "CHECK_SWING_CONTACT",
    "BUNTING_PLAY",
    "HOMERUN_BALL",
    "HOMERUN_BATTER",
    "GROUND_RULE_DOUBLE",
    "CLOSE_SAFE_AT_FIRST",
    "CLOSE_OUT_AT_FIRST",
    "CLOSE_SAFE_AT_SECOND",
    "CLOSE_OUT_AT_SECOND",
    "STEAL_SECOND",
    "CAUGHT_STEALING_SECOND",
    "CLOSE_SAFE_AT_THIRD",
    "CLOSE_OUT_AT_THIRD",
    "STEAL_THIRD",
    "CAUGHT_STEALING_THIRD",
    "CLOSE_SAFE_AT_HOME",
    "CLOSE_OUT_AT_HOME",
    "STEAL_HOME",
    "CAUGHT_STEALING_HOME",
    "SPECTACULAR_CATCH",
    "STRIKEOUT",
    "STRIKEOUT_BATTER",
    "STRIKEOUT_PITCHER",
    "STRIKEOUT_LOOKING_HIGH_LOW",
    "STRIKEOUT_LOOKING_CORNER",
    "WALK_HIGH_LOW",
    "WALK_CORNER",
    "PITCHER_CATCHES_COMEBACKER",
    "PITCHER_MISSES_COMEBACKER",
    "PITCHER_HIT_BY_COMEBACKER",
    "PITCHER_GETS_BATTER_OUT",
    "INFIELDER_FIELDS_BALL",
    "INFIELDER_FIELDS_BALL_AND_THROWS",
    "CUTOFF_MAN_FOR_OUT",
    "CUTOFF_MAN_NO_OUT",
    "FIELDER_CATCHES",
    "DOUBLEPLAY_KILLED_BY_SLIDE",
    "1ST_OF_2_PART_FULL_PLAY",
    "2ND_OF_2_PART_FULL_PLAY",
    "STANDARD_DOUBLE_PLAY",
    "HOME_PLATE_COLLISION",
    "HIT_BY_PITCH",
    "WILD_PITCH",
    "SACRIFICE_FLY"
};

// The base the runner is after.
void cStealThrowEvent::SetBase(int base)
{
    mBase = base;
}

// The base the pitcher throws to.
void cPickoffThrowEvent::SetBase(int base)
{
    mBase = base;
}

// The bases where the fielders could put two runners out.
void cDoublePlayPossibleEvent::SetBases(int first, int second)
{
    mFirstBase = first;
    mSecondBase = second;
}

// How long before the second runner the ball would be there, in seconds.
void cDoublePlayPossibleEvent::SetMargin(float margin)
{
    mMargin = margin;
}

// The runner who is chased.
void cChaseRunnerEvent::SetRunner(cPlayer* runner)
{
    mRunner = runner;
}

// The fielder who chases them.
void cChaseRunnerEvent::SetFielder(cPlayer* fielder)
{
    mFielder = fielder;
}

// A base behind the runner's own is a retreat. Otherwise how they got there decides, as numbered by
// the caller.
void cRunnerReachedBaseEvent::Set(int base, cPlayer* runner, int how, int changed)
{
    mHow = -1;
    mRunner = runner;
    mBase = base;
    if (base < runner->GetInt30())
        mHow = 4;
    else if (how == 2)
        mHow = 0;
    else if (how == 4)
        mHow = 1;
    else if (how == 5)
        mHow = 2;
    else if (how == 6 || how == 3)
        mHow = 3;
    mChanged = changed;
}

// The fielder, who threw the ball, how it was caught and what the ball was on.
void cCaughtEvent::Set(cPlayer* player, cPlayer* thrower, int kind, int play)
{
    mPlayer = player;
    mThrower = thrower;
    mKind = kind;
    mPlay = play;
}

// How a runner was put out: the roster indexes of the player, of the fielder who did it and of the
// one who threw the ball, the base, and how far from the nearest base the runner was.
void cRunnerOutEvent::Set(int kind, unsigned char runner, int base, unsigned char fielder,
                          unsigned char thrower, float baseDistance)
{
    mRunnerIndex = runner;
    mFielderIndex = fielder;
    mThrowerIndex = thrower;
    mKind = kind;
    mBaseDistance = baseDistance;
    mBase = base;
}
