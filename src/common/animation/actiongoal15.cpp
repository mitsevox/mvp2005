// Action kinds 15 (a player's reaction), 9 (a wait), 16 (what a batter does between pitches) and
// 17 (the batter's step in the box).
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

// Plays the animation for the goal's number, which the choosers read, and is done once the player
// is in it.
int cActionGoal15::Update(cPlayer* player)
{
    unsigned int animation = 0;
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    switch (mUnk48) {
    case 0:
    case 15:
    case 18:
        return 0;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 16:
    case 17:
        animation = 0x64FBD939;
        break;
    case 5:
        if (!IsAnimationCode4(player, 0)) {
            animation = 0x64FBD939;
            break;
        }
        // Falls through: in animation code 4 the player reacts as in the cases below.
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
        animation = 0x64E185D4;
        break;
    }
    player->mRecord734.SetInUse(kValue18, mUnk48);
    fn_80381E9C(node, animation, 0, 0);
    if (node->mKindId == animation) {
        mUnk48 = 0;
        return 0;
    }
    return 1;
}

// Starts a wait with no length.
void cActionGoal9::Reset()
{
    mEvent = 2;
    mUnk4C = -1.0f;
    mUnk48 = -1.0f;
}

// Sets how long the wait lasts, and returns the goal.
cActionGoal9* cActionGoal9::SetLength(float seconds)
{
    mUnk4C = -1.0f;
    mUnk48 = seconds;
    return this;
}

// Works out when the wait ends as it starts, and waits until then.
int cActionGoal9::Update(cPlayer*)
{
    float now = GetMovementRequestOwner(this)->mScene->GetFrameTime();
    if (mUnk0C <= 2 && mUnk48 > 0.0f)
        mUnk4C = now + mUnk48;
    if (now > mUnk4C)
        return 0;
    RaiseUnk0C(4);
    return 1;
}

// Moves the plan on by the wait, with the player where they are.
void cActionGoal9::SelectMovement(cPlayer*, cChooseTarget* target, int event, float, COORD3* points,
                                  int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    target->AddPlanTime(mUnk48);
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

// Any two waits are the same.
bool cActionGoal9::HasSameGoal(const cActionGoal9* other)
{
    return other ? true : false;
}

// Starts with no animation asked for.
void cActionGoal16::Reset()
{
    mUnk48 = 0;
}

// Plays the animation for the goal's number. Numbers 3 and 7 play only out of a swing.
int cActionGoal16::Update(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    unsigned int animation;
    switch (mUnk48) {
    case 1:
        animation = 0x128EDBC5;
        break;
    case 2:
        animation = 0x85882CD7;
        break;
    case 5:
        animation = 0x1BD7330D;
        break;
    case 6:
        animation = 0x9913AB0D;
        break;
    case 3:
        animation = 0x4FD07A76;
        break;
    case 7:
        animation = 0xFBCD00CC;
        break;
    case 4:
        animation = 0x99F6097B;
        break;
    case 8:
        animation = 0x87D389D9;
        break;
    case 9:
        animation = 0xBFED16BE;
        break;
    default:
        return 0;
    }
    unsigned int kind = node->mKindId;
    if (kind == animation) {
        mUnk48 = 0;
        return player->mScene->mMode == 3 ? 2 : 0;
    }
    if ((mUnk48 == 3 && kind != 0x53CFCF84)
        || (mUnk48 == 7 && kind != 0x18AC23C2)) {
        mUnk48 = 0;
        return player->mScene->mMode == 3 ? 2 : 0;
    }
    fn_80381E9C(node, animation, 0, 0);
    return 1;
}

// Never the same: a new one always starts over.
bool cActionGoal16::HasSameGoal(const cActionGoal16*)
{
    return false;
}

// Clears the step the batter is to take.
void cActionGoal17::Reset()
{
    mUnk48 = 0;
    mUnk4C = 0;
    mUnk50 = 0;
}
