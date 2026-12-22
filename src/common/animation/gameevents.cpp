// What the game events' records are filled in with before they are raised (gameevent.h). Provisional
// home: the code sits in the animation object, between the leave events and the registration.
#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"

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

// The two runners the fielders could get out.
void cDoublePlayPossibleEvent::SetRunners(cPlayer* first, cPlayer* second)
{
    mFirstRunner = first;
    mSecondRunner = second;
}

// Unknown use: a number that goes with the two runners.
void cDoublePlayPossibleEvent::SetUnk10(float value)
{
    mUnk10 = value;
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

// Who caught what kind of ball, and two numbers whose use is unknown.
void cCaughtEvent::Set(cPlayer* player, int unk10, int kind, int unk14)
{
    mPlayer = player;
    mUnk10 = unk10;
    mKind = kind;
    mUnk14 = unk14;
}

// How a runner was put out: the roster indexes of the player and of up to two fielders, the base, and
// how far from the nearest base the runner was.
void cRunnerOutEvent::Set(int kind, unsigned char runner, int base, unsigned char thrower,
                          unsigned char fielder, float baseDistanceSquared)
{
    mRunnerIndex = runner;
    mThrowerIndex = thrower;
    mFielderIndex = fielder;
    mKind = kind;
    mBaseDistanceSquared = baseDistanceSquared;
    mBase = base;
}
