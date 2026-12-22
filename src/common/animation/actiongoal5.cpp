#include "common/animation/actiongoal5.h"

// Restores the default fielding selection before the action's parameters arrive.
void cActionGoalUnk5::Reset()
{
    mEvent = 3;
    mAnimation = 1;
    mUnk4C = 0;
    mTargetPlayer = 0;
    mUnk54 = 0;
    mUnk60 = 0;
}

// Supplies the fielding point for the animation selection.
cActionGoalUnk5* cActionGoalUnk5::SetDestination(COORD3 destination)
{
    StoreDestination(destination);
    return this;
}

// Supplies the other player's state for the two-player fielding option.
void cActionGoalUnk5::SetTargetPlayer(cPlayer* player)
{
    mTargetPlayer = player;
}

// Sets the selector used when choosing the fielding animation.
cActionGoalUnk5* cActionGoalUnk5::SelectAnimation(int animation)
{
    mAnimation = animation;
    return this;
}

// Resolves the requested selection against the acting fielder's current state.
int cActionGoalUnk5::GetSelection(cPlayer* player)
{
    return GetSelectionForPlayer(player);
}

// A negative selection time leaves the fielding task's default in place.
float cActionGoalUnk5::GetSelectionTime()
{
    float time = 60.0f;
    float selectionTime = -1.0f;
    ReadSelection(&selectionTime, 0);
    if (selectionTime >= 0.0f)
        time = selectionTime;
    return time;
}
