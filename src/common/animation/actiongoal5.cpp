#include "common/animation/actiongoal5.h"

// Plays the throw picked for the goal.
extern "C" int fn_8029A308(cActionGoalUnk5* goal, cPlayer* player, int selection);
// The throw to play for a requested selection.
extern "C" int fn_8029ADC8(cActionGoalUnk5* goal, int selection);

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

// Runs the throw. A player marked at +0x570 plays one animation of its own instead when the goal
// asks for it.
int cActionGoalUnk5::Update(cPlayer* player)
{
    if (player->mInt98 == 1 && mUnk60 == 1)
        return UpdateAnimationC331A6BF(player);
    return fn_8029A308(this, player, fn_8029ADC8(this, mAnimation));
}

// Plays that animation. Done, with the player's mark taken off, once nothing is left of the one
// before it.
int cActionGoalUnk5::UpdateAnimationC331A6BF(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    fn_80381E9C(node, 0xC331A6BF, 0, 0);
    if (node->mKindId == 0xC331A6BF && !node->GetPreviousAnimationKind()) {
        player->mInt98 = 0;
        return 0;
    }
    return 1;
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

// The animation event behind an event number, as a throw plays it. Event 3 lets go of the ball.
unsigned int cActionGoalUnk5::GetEventKey(int event)
{
    unsigned int key = 0;
    switch (event) {
    case 2:
        key = lbl_806242B4;
        break;
    case 3:
        key = 0x2F71A764;
        break;
    }
    return key;
}
