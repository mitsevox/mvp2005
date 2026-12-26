// choicehelpers.cpp: queries for a player's selected animation code and heading.
// The file name and its inner unit placement are provisional. The code follows the actor's
// track methods and precedes the random chooser (anchor 0x8027011C). The helpers are called
// by the animation unit and by gameplay code that selects or tests a player's animation.
#include "common/assetmanager/resource_model_banks.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/render/stadiumrender.h"
#include "gamelib/animlib/animgraph.h"
#include "common/animation/chooser.h"
#include "common/input/controllers.h"

// Whether point is on the side of a base that faces the base before it: at first, the home side of
// the line from first to third; at second, first's side of the line from home to second; and so on
// round to home (3).
int IsNearerPreviousBase(int base, const COORD3* point) {
    COORD3 position;
    switch (base) {
    case 3:
        return point->x > point->z;
    case 1:
        return point->x < point->z;
    case 0:
        position = GetBasePosition(0);
        return point->x < position.z - point->z;
    case 2:
        position = GetBasePosition(2);
        return position.x - point->x < point->z;
    }
    return 1;
}

// Finds the base nearest player and passes back its number and squared distance. True when the base
// is within 40 feet and is the one runner is at; previousSide then says which side of it runner is
// on (IsNearerPreviousBase), and is 1 otherwise.
int FindBaseWithRunner(cPlayer* player, cPlayer* runner, int* base, int* previousSide,
                       float* distanceSquared) {
    *base = player->GetNearestBase(distanceSquared);
    int found = 0;
    *previousSide = 1;
    if (*distanceSquared < 230400.0f && *base == runner->cPlayerRunner::mInt30) {
        *previousSide = IsNearerPreviousBase(*base, &runner->mPosition);
        found = 1;
    }
    return found;
}

// Whether point is clear of the base along the base path: more than 15 inches short of it when
// previousSide is set, else more than 15 past it. Home (3) always looks past it, and by 18 inches
// when corner is wanted. corner, when not 0, receives the base's position moved by that distance.
bool IsClearOfBase(int base, const COORD3* point, int previousSide, COORD3* corner) {
    bool clear = true;
    const float offset = 15.0f;
    COORD3 position = GetBasePosition(base);
    switch (base) {
    case 3:
        if (corner)
            position.x += 18.0f;
        else
            position.x += offset;
        clear = point->x > position.x;
        break;
    case 1:
        if (previousSide) {
            position.x -= offset;
            clear = point->x < position.x;
        } else {
            position.z -= offset;
            clear = point->z < position.z;
        }
        break;
    case 0:
        if (previousSide) {
            position.z -= offset;
            clear = point->z < position.z;
        } else {
            position.x += offset;
            clear = point->x > position.x;
        }
        break;
    case 2:
        if (previousSide) {
            position.z += offset;
            clear = point->z > position.z;
        } else {
            position.x -= offset;
            clear = point->x < position.x;
        }
        break;
    }
    if (corner)
        *corner = position;
    return clear;
}

// Which of eight directions the right stick points in, 45 degrees each: 0 to 7, with 0 around a stick
// angle of -90 degrees. With relative set the direction is measured from the left stick's instead.
int GetRightStickOctant(int slot, int relative) {
    float angle = ReadControllerAngle(slot, CONTROL_FIELDER_RIGHT_STICK);
    float direction = angle;
    if (relative) {
        float other = ReadControllerAngle(slot, CONTROL_FIELDER_MOVE);
        direction = AngleBetween(angle, other);
    } else {
        direction = angle + 1.5707964f;
        if (direction > 3.1415927f)
            direction -= 6.2831855f;
    }
    if (direction > -0.3926991f) {
        if (direction > 1.1780972f) {
            if (direction > 1.9634955f) {
                return direction > 2.7488937f ? 4 : 3;
            }
            return 2;
        }
        return direction > 0.3926991f;
    }
    if (direction > -1.9634955f)
        return direction > -1.1780972f ? 7 : 6;
    return direction > -2.7488937f ? 5 : 4;
}

// The same for the left stick; with relative set, measured from the right stick's direction.
int GetLeftStickOctant(int slot, int relative) {
    float angle = ReadControllerAngle(slot, CONTROL_FIELDER_MOVE);
    float direction = angle;
    if (relative) {
        float other = ReadControllerAngle(slot, CONTROL_FIELDER_RIGHT_STICK);
        direction = AngleBetween(angle, other);
    } else {
        direction = angle + 1.5707964f;
        if (direction > 3.1415927f)
            direction -= 6.2831855f;
    }
    if (direction > -0.3926991f) {
        if (direction > 1.1780972f) {
            if (direction > 1.9634955f) {
                return direction > 2.7488937f ? 4 : 3;
            }
            return 2;
        }
        return direction > 0.3926991f;
    }
    if (direction > -1.9634955f)
        return direction > -1.1780972f ? 7 : 6;
    return direction > -2.7488937f ? 5 : 4;
}

// Uses the target heading when set, otherwise the player's current heading.
float GetTargetHeading(cPlayer* player, cChooseTarget* target) {
    float heading = 0.0f;
    if (target && (target->mFlags & 1))
        heading = target->GetHeading();
    else
        heading = player->mNodes618[0]->GetHeading();
    return heading;
}

const char* gActionStateNames = ACTION_STATE_NAMES;     // nothing reads this one

// A supplied target takes precedence over the player's current animation code.
int GetAnimationCode(cPlayer* player, cChooseTarget* target) {
    if (!target)
        return player->mNodes618[0]->mAnimationCode;
    return target->mAnimationCode;
}

// Tests for animation code 4 using the target when supplied.
bool IsAnimationCode4(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 4;
}

// Tests for animation code 5 using the target when supplied.
bool IsAnimationCode5(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 5;
}

// Tests for animation code 6 using the target when supplied.
bool IsAnimationCode6(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 6;
}

// Tests for animation code 7 using the target when supplied.
bool IsAnimationCode7(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 7;
}

// Tests for animation code 8 using the target when supplied.
bool IsAnimationCode8(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 8;
}

// Tests for animation code 10 using the target when supplied.
bool IsAnimationCode10(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 10;
}

// Tests for animation code 11 using the target when supplied.
bool IsAnimationCode11(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 11;
}

// Tests for animation code 12 using the target when supplied.
bool IsAnimationCode12(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 12;
}

// Tests for animation code 13 using the target when supplied.
bool IsAnimationCode13(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 13;
}

// Tests for animation code 14 using the target when supplied.
bool IsAnimationCode14(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 14;
}

// Tests for animation code 15 using the target when supplied.
bool IsAnimationCode15(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 15;
}

// Tests for animation code 16 using the target when supplied.
bool IsAnimationCode16(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 16;
}

// Tests for animation code 17 using the target when supplied.
bool IsAnimationCode17(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 17;
}

// Tests for animation code 20 using the target when supplied.
bool IsAnimationCode20(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 20;
}

// Tests for animation code 24 using the target when supplied.
bool IsAnimationCode24(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 24;
}

// Tests for animation code 27 using the target when supplied.
bool IsAnimationCode27(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 27;
}

// Tests for animation code 28 using the target when supplied.
bool IsAnimationCode28(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 28;
}

// Tests for animation code 29 using the target when supplied.
bool IsAnimationCode29(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 29;
}

// Tests for animation code 30 using the target when supplied.
bool IsAnimationCode30(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 30;
}

// Tests for animation code 32 using the target when supplied.
bool IsAnimationCode32(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 32;
}

// Tests for animation code 33 using the target when supplied.
bool IsAnimationCode33(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 33;
}

// Tests for animation code 34 using the target when supplied.
bool IsAnimationCode34(cPlayer* player, cChooseTarget* target) {
    return GetAnimationCode(player, target) == 34;
}

// Tests the selected animation code against the group from 20 through 27.
bool IsAnimationCode20To27(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    switch (code) {
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
        matches = true;
        break;
    }
    return matches;
}

// Tests the selected animation code against the group from 13 through 15.
bool IsAnimationCode13To15(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    switch (code) {
    case 13:
    case 14:
    case 15:
        matches = true;
        break;
    }
    return matches;
}

// Accepts either of the paired animation codes 28 and 29.
bool IsAnimationCode28Or29(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    switch (code) {
    case 28:
    case 29:
        matches = true;
        break;
    }
    return matches;
}

// Accepts either of the paired animation codes 30 and 31.
bool IsAnimationCode30Or31(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    switch (code) {
    case 30:
    case 31:
        matches = true;
        break;
    }
    return matches;
}

// Tests whether the selected animation code is 22 or 25.
bool IsAnimationCode22Or25(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    if (code == 22 || code == 25)
        matches = true;
    return matches;
}

// Tests whether the selected animation code is 23 or 26.
bool IsAnimationCode23Or26(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    if (code == 23 || code == 26)
        matches = true;
    return matches;
}

// Tests the selected animation code against the group 3, 4, 7 and 16.
bool IsAnimationCode3_4_7Or16(cPlayer* player, cChooseTarget* target) {
    switch (GetAnimationCode(player, target)) {
    case 3:
    case 4:
    case 7:
    case 16:
        return true;
    default:
        return false;
    }
}

// Whether the selected animation is one of 3, 4, 7, 16 and 20, or is 12 in its first 0.1 seconds, or
// is one of 13 to 15 and has run for more than 0.8. A supplied target counts as time 0.
bool IsStandingAnimation(cPlayer* player, cChooseTarget* target) {
    int code = GetAnimationCode(player, target);
    float time = 0.0f;
    if (!target)
        time = player->mNodes618[0]->GetAnimationTime(0);
    switch (code) {
    case 3:
    case 4:
    case 7:
    case 16:
    case 20:
        return true;
    case 12:
        return time <= 0.1f;
    case 13:
    case 14:
    case 15:
        return time > 0.8f;
    }
    return false;
}

// Tests whether the selected animation code is 9 or 11.
bool IsAnimationCode9Or11(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    if (code == 9 || code == 11)
        matches = true;
    return matches;
}

// Whether the selected animation is one of 9 to 11 and 24 to 26, or is 12 and has run for more than
// 0.1 seconds. The fielder and the movement goals ask it of the animation that is playing.
bool IsRunningAnimation(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    float time = 0.0f;
    if (!target)
        time = player->mNodes618[0]->GetAnimationTime(0);
    switch (code) {
    case 9:
    case 10:
    case 11:
    case 24:
    case 25:
    case 26:
        matches = true;
        break;
    case 12:
        matches = time > 0.1f;
        break;
    case 13:
    case 14:
    case 15:
        break;
    default:
        matches = false;
        break;
    }
    return matches;
}

// Tests the selected animation code against the group from 16 through 19.
bool IsAnimationCode16To19(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    switch (code) {
    case 16:
    case 17:
    case 18:
    case 19:
        matches = true;
        break;
    }
    return matches;
}

// Tests whether the selected animation code is 14 or 19.
bool IsAnimationCode14Or19(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    if (code == 14 || code == 19)
        matches = true;
    return matches;
}

// Tests for animation codes 22 or 25 for the player, fielding and animation callers at this entry.
bool IsAnimationCode22Or25Alternate(cPlayer* player, cChooseTarget* target) {
    bool matches = false;
    int code = GetAnimationCode(player, target);
    if (code == 22 || code == 25)
        matches = true;
    return matches;
}
