#include "common/animation/userpickupballgoal.h"

#include "common/ai/player/player.h"
#include "common/ai/runner/runattrib.h"
#include "common/animation/chooser.h"
#include <math.h>

// A nearly zero direction leaves the pickup free to choose the player's heading.
cUserPickupBallGoal* cUserPickupBallGoal::SetHeading(const COORD3& direction)
{
    if (direction.x * direction.x + direction.y * direction.y +
        direction.z * direction.z < 0.01f) {
        mHasHeading = 0;
    } else {
        float heading = atan2f(direction.x, direction.z);
        mHeading = heading;
        mHasHeading = 1;
    }
    return this;
}

// Supplies the scale used to look up the fielder's run speed for this pickup.
cUserPickupBallGoal* cUserPickupBallGoal::SetRunSpeedScale(float scale)
{
    mRunSpeedScale = scale;
    mHasRunSpeedScale = 1;
    return this;
}

// Supplies the fielding mode checked when deciding whether to reuse a pickup.
void cUserPickupBallGoal::SetUnk60(int value)
{
    mUnk60 = value;
}

// Updates the pickup switch selected by the fielding caller.
cUserPickupBallGoal* cUserPickupBallGoal::SetFlag23(int enabled)
{
    mFlag23 = enabled;
    return this;
}

// Groups the fielding node's animation kind for pickup selection.
int cUserPickupBallGoal::GetPickupGroup(const cAnimationNode* node)
{
    switch ((int)node->mKindId) {
    case (int)0xEE1B6C46:
    case (int)0x8249F53C:
    case (int)0x9CEA8000:
    case (int)0xE433AA50:
    case (int)0xF4318E1D:
    case 0x1F8D6080:
    case 0x512ADB3C:
        return 2;
    case (int)0xDDC7F61B:
    case 0x6545C691:
        return 4;
    case (int)0x97DAA625:
    case (int)0x9FE2E6D1:
    case (int)0xB9FDE5E3:
    case (int)0xCA50EF74:
    case (int)0xFBBC2A99:
    case 0x1A9F719F:
    case 0x4901B7BC:
    case 0x5112B944:
    case 0x51A70327:
        return 3;
    case (int)0xA68012D3:
    case (int)0x8C1988B6:
    case (int)0x8CFB37B7:
    case (int)0x9D803AF7:
    case (int)0xDB7AB022:
    case (int)0xC0F46231:
    case (int)0xE14981C4:
    case (int)0xE9868307:
    case 0x34CFAED1:
    case 0x0C0032D1:
    case 0x07CBFA4B:
    case 0x0E246B08:
    case 0x36E74862:
    case 0x5C53C627:
    case 0x7BF65171:
        return 1;
    default:
        return 0;
    }
}

// Tests the zero selection used by the pickup animation branches.
bool cUserPickupBallGoal::IsUnkCCZero()
{
    return mUnkCC == 0;
}

// Resolves the pickup approach for the player's movement and the live ball.
int cUserPickupBallGoal::GetRunupSelection(cPlayer* player, cBallActor* ball, bool mode3Or4,
                                         bool option1, bool option2)
{
    return SelectRunup(player, ball, mode3Or4, option1, option2);
}

// Runs down the pickup intervals once per frame and starts the second when requested.
void cUserPickupBallGoal::UpdateTimers()
{
    mTimer88 -= gFrameStep * (1.0f / 60.0f);
    if (mTimer88 > 0.0f)
        mFlag23 = 0;

    if (mFlag22) {
        mTimer74 -= gFrameStep * (1.0f / 60.0f);
    } else if (mFlag23) {
        mTimer74 = -1.0f / 60.0f;
        mFlag22 = 1;
        mTimer88 = 1.0f / 3.0f;
    }
}

// Returns zero when the pickup should use the default running pace.
float cUserPickupBallGoal::GetRunSpeed(cPlayer* player)
{
    float speed = 0.0f;
    if (mHasRunSpeedScale)
        speed = player->GetScaledRunSpeed(mRunSpeedScale);
    return speed;
}

// Gives the points of the move being made, and leaves the choice of the next one open.
void cUserPickupBallGoal::SelectMovement(cPlayer*, cChooseTarget* target, int, float,
                                         COORD3* points, int* selection, int pointCount)
{
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 0;
}

// Carries the requested heading, running pace and fielding mode into this pickup.
bool cUserPickupBallGoal::CopyOverrides(const cUserPickupBallGoal* other)
{
    if (other) {
        mHeading = other->mHeading;
        mUnk60 = other->mUnk60;
        mHasHeading = other->mHasHeading;
        mRunSpeedScale = other->mHasRunSpeedScale ? other->mRunSpeedScale : -1.0f;
        mHasRunSpeedScale = other->mHasRunSpeedScale;
        mFlag23 = other->mFlag23;
        return true;
    }
    return false;
}

// Supplies a shorter pickup delay when the player's fielding switch is on.
float cUserPickupBallGoal::GetPickupDelay(const cPlayer* player)
{
    float delay = 1.5f;
    float specialDelay = 0.8f;
    return !player->mFlag71C_2000 ? delay : specialDelay;
}
