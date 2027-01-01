// Action kinds 15 (a player's reaction), 9 (a wait), 16 (what a batter does between pitches) and
// 17 (the batter's step in the box).
#include "common/animation/chooser.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/general/aimanager.h"
#include "common/animation/movementgoal.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/interface/pitchmeter.h"

// Plays the animation for the goal's number, which the choosers read, and is done once the player
// is in it.
int cUmpireSignalGoal::Update(cPlayer* player)
{
    unsigned int animation = 0;
    cAnimationNode* node = player->mNodes618[0];
    switch (mSignal) {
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
    player->mChooserValues.SetInUse(kValue18, mSignal);
    node->SetState(animation, false, 0);
    if (node->mKindId == animation) {
        mSignal = 0;
        return 0;
    }
    return 1;
}

// Starts a wait with no length.
void cWaitGoal::Reset()
{
    mEvent = 2;
    mUnk4C = -1.0f;
    mUnk48 = -1.0f;
}

// Sets how long the wait lasts, and returns the goal.
cWaitGoal* cWaitGoal::SetLength(float seconds)
{
    mUnk4C = -1.0f;
    mUnk48 = seconds;
    return this;
}

// Works out when the wait ends as it starts, and waits until then.
int cWaitGoal::Update(cPlayer*)
{
    float now = GetMovementRequestOwner(this)->mScene->GetFrameTime();
    if (mStage <= 2 && mUnk48 > 0.0f)
        mUnk4C = now + mUnk48;
    if (now > mUnk4C)
        return 0;
    RaiseStage(4);
    return 1;
}

// Moves the plan on by the wait, with the player where they are.
void cWaitGoal::SelectMovement(cPlayer*, cChooseTarget* target, int event, float, COORD3* points,
                                  int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    target->AddPlanTime(mUnk48);
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

// Any two waits are the same.
bool cWaitGoal::HasSameGoal(const cWaitGoal* other)
{
    return other ? true : false;
}

// Starts with no animation asked for.
void cGestureGoal::Reset()
{
    mGesture = 0;
}

// Plays the animation for the goal's number. Numbers 3 and 7 play only out of a swing.
int cGestureGoal::Update(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    unsigned int animation;
    switch (mGesture) {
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
        mGesture = 0;
        return player->mScene->mMode == 3 ? 2 : 0;
    }
    if ((mGesture == 3 && kind != 0x53CFCF84)
        || (mGesture == 7 && kind != 0x18AC23C2)) {
        mGesture = 0;
        return player->mScene->mMode == 3 ? 2 : 0;
    }
    node->SetState(animation, false, 0);
    return 1;
}

// Never the same: a new one always starts over.
bool cGestureGoal::HasSameGoal(const cGestureGoal*)
{
    return false;
}

// Clears the step the batter is to take.
void cBatterStepGoal::Reset()
{
    mStep = 0;
    mIsStepping = 0;
    mUnk50 = 0;
}

// Shares what the step is still short of its place in the box over the frames left before the feet
// land: by a longer or shorter stride along an axis on which the step covers more than 10 feet, else by
// moving the player over. Returns 1 once the feet have landed.
int cBatterStepGoal::FitStep(cPlayer* player)
{
    cChooseTarget target(player);
    cChooseTarget* plan = &target;
    int landed = 0;
    float time;
    float standTime;
    COORD3 end;
    COORD3 endDirection;
    int step = player->mNodes618[0]->PlayAhead(plan, player->mNodes618[0]->mKindId, 0xA0756559,
                                               &time, 0);
    int stand = player->mNodes618[0]->PlayAhead(plan, 0x94C34DBD, gStartEvent, &standTime, &end,
                                                &endDirection, 0, 2);
    int index = player->mScene->mUnk700->mUnk3A4->GetBoxPlaceIndex();
    COORD3 place = player->mScene->mUnk700->mUnk3A4->GetAdjustedBoxPlace(index);
    if ((step & cAnimationNode::kReached) && (stand & cAnimationNode::kReached)) {
        int frames = (int)(float)floor(time * 60.0f / gFrameStep + 0.5f);
        if (frames > 0) {
            COORD3 shift = Subtract(place, end);
            shift.y = 0.0f;
            COORD3 position = player->mPosition;
            COORD3 wanted = Subtract(place, position);
            COORD3 planned = Subtract(end, position);
            float stretchX = 1.0f;
            float stretchZ = 1.0f;
            if (Abs(planned.x) > 120.0f) {
                shift.x = 0.0f;
                stretchX = wanted.x / planned.x;
            }
            if (Abs(planned.z) > 120.0f) {
                shift.z = 0.0f;
                stretchZ = wanted.z / planned.z;
            }
            player->ShiftBy(Divide(shift, frames), stretchX, stretchZ, frames);
        }
    } else if (step & 1) {
        landed = 1;
    }
    return landed;
}

// Has the batter step closer to the plate or away from it: from the stance into the step, and on to
// a new stance at the next place in the box.
int cBatterStepGoal::Update(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    unsigned int animation;
    int moves = 0;
    int stepping;
    player->ShiftBy(gZeroCoord3, 1.0f, 1.0f, 0);
    switch (mStep) {
    case 2:
        animation = 0xBF270656;
        moves = 1;
        break;
    case 1:
        animation = 0x3C188866;
        moves = 1;
        break;
    case 3:
        animation = 0x62F631D0;
        break;
    default:
        animation = 0;
        break;
    }
    if (moves) {
        if (!mIsStepping) {
            if (node->mKindId == 0x94C34DBD) {
                node->SetState(animation, false, 0);
                mUnk50 = 1;
            } else {
                node->SetState(0x94C34DBD, false, 0);
            }
            if (mUnk50 && node->mKindId == animation && node->GetPreviousAnimationKind() == 0) {
                int current = player->mScene->mUnk700->mUnk3A4->GetBoxPlaceIndex();
                // The middle place unless the batter is there already; the ends stay in the box.
                int next = 1;
                if (mStep == 1) {
                    if (current == 0)
                        next = 1;
                    else if (current == 1)
                        next = 2;
                } else if (mStep == 2) {
                    if (current == 2)
                        next = 1;
                    else if (current == 1)
                        next = 0;
                }
                COORD3 place = player->mScene->mUnk700->mUnk3A4->GetBoxPlace(next);
                player->SetVec320(place);
                node->SetState(0x94C34DBD, false, 0);
                mIsStepping = 1;
            }
            stepping = 1;
        } else if (node->mKindId != animation) {
            Finish();
            stepping = 0;
        } else if (FitStep(player)) {
            Finish();
            stepping = 0;
        } else {
            stepping = 1;
        }
    } else if (node->mKindId != animation) {
        node->SetState(animation, false, 0);
        stepping = 1;
    } else {
        mStep = 0;
        stepping = 0;
    }
    return stepping;
}

// Ends the step: the batter's zones move with them, and the pitching meter is told.
void cBatterStepGoal::Finish()
{
    Reset();
    GetMovementRequestScene(this)->mUnk700->mUnk3A4->SetUpZones();
    GetMovementRequestScene(this)->mPitchMeter->mBatterMoved = 1;
}
