#include "common/animation/catchgoal.h"

extern const COORD3 lbl_805DED28[];

// Uses an explicit catch direction when supplied or selects one from the fielding table.
COORD3 cCatchGoal::GetDirection()
{
    if (mUseDirection)
        return mDirection;
    return lbl_805DED28[mUnkA0];
}

// Records the fielding position to use when selecting the catch animation.
cCatchGoal* cCatchGoal::SetDestination(COORD3 destination)
{
    mDestination = destination;
    mHasDestination = 1;
    return this;
}

// Pins the supplied selector so the catch uses it in place of normal selection.
cCatchGoal* cCatchGoal::SelectAnimation(int animation)
{
    mAnimation = animation;
    mUseAnimation = 1;
    return this;
}

// Copies the fielding caller's low bit into catch flag 16.
cCatchGoal* cCatchGoal::SetFlag16(int enabled)
{
    mFlag16 = enabled;
    return this;
}

// Copies the fielding caller's low bit into catch flag 15.
cCatchGoal* cCatchGoal::SetFlag15(int enabled)
{
    mFlag15 = enabled;
    return this;
}

// Enables the catch option tested during the animation decision.
cCatchGoal* cCatchGoal::EnableFlag12()
{
    mFlag12 = 1;
    return this;
}

// Supplies two vectors for the catch path that sets flag 20.
cCatchGoal* cCatchGoal::Unk8027DE3C(const COORD3& first, const COORD3& second)
{
    mUnkB0 = first;
    mUnkBC = second;
    mFlag20 = 1;
    return this;
}

// Supplies two vectors for the catch path that sets flag 19.
cCatchGoal* cCatchGoal::Unk8027DE88(const COORD3& first, const COORD3& second)
{
    mUnkB0 = first;
    mUnkBC = second;
    mFlag19 = 1;
    return this;
}

// Pins selector 8 for the fielding setup path.
cCatchGoal* cCatchGoal::SelectAnimation8()
{
    SelectAnimation(8);
    return this;
}

// Enables the fielding option carried in catch flag 18.
cCatchGoal* cCatchGoal::EnableFlag18()
{
    mFlag18 = 1;
    return this;
}

// Pins selector 26 or 27 for the fielding action and sets request mode 2.
cCatchGoal* cCatchGoal::Unk8027DF1C(int mode)
{
    if (mode == 1) {
        SelectAnimation(27);
        mFlag12 = 1;
    } else {
        SelectAnimation(26);
    }
    mUnk7C = 2;
    return this;
}

// Selects the same request mode without changing the animation override.
void cCatchGoal::SetUnk7CTo2()
{
    mUnk7C = 2;
}

// Requests a table direction and restores the secondary request mode to its default.
cCatchGoal* cCatchGoal::Unk8027DF88(int index)
{
    mUnkA0 = index;
    mUnk9C = -1;
    mFlag14 = 1;
    return this;
}

// Sets the direction index for the secondary mode 0 request.
cCatchGoal* cCatchGoal::Unk8027DFA8(int index)
{
    mUnkA0 = index;
    mUnk9C = 0;
    return this;
}

// Supplies an explicit direction for the secondary mode 0 request.
void cCatchGoal::Unk8027DFBC(int index, const COORD3& direction)
{
    mDirection = direction;
    mUseDirection = 1;
    Unk8027DFA8(index);
}

// Sets the direction index for the secondary mode 1 request.
cCatchGoal* cCatchGoal::Unk8027E008(int index)
{
    mUnkA0 = index;
    mUnk9C = 1;
    return this;
}

// Supplies an explicit direction for the secondary mode 1 request.
void cCatchGoal::Unk8027E01C(int index, const COORD3& direction)
{
    mDirection = direction;
    mUseDirection = 1;
    Unk8027E008(index);
}

// Selects the direction table entry without changing the secondary mode.
void cCatchGoal::SetUnkA0(int index)
{
    mUnkA0 = index;
}

// Updates the catch option selected by fielding task kind 20.
cCatchGoal* cCatchGoal::SetFlag23(int enabled)
{
    mFlag23 = enabled;
    return this;
}

// Checks the option set by the fielding catch setup.
bool cCatchGoal::HasFlag12()
{
    return mFlag12 != 0;
}

// Combines the fielding time with the catch goal's timing offset.
float cCatchGoal::GetCombinedTime()
{
    return mUnk84 + mUnkD4;
}
