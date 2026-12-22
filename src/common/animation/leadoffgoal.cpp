// The goal of a runner on a lead (action kind 12): turns them on the spot, moves them further off
// the base or back towards it, and sends them back to it.
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/clamp.h"

// Clears the request for a new move.
void cActionGoal12::Reset()
{
    mEvent = 6;
    mMove = 0;
    mReturnKind = 0;
    mUnk70 = 0;
    mPlayRate = -1.0f;
    mTime = -1.0f;
    mStart = gZeroCoord3;
    mStartHeading = 0.0f;
    mStartTime = -1.0f;
}

// How fast the move plays, held from 0.1 to 10 times its own speed.
void cActionGoal12::SetPlayRate(float rate)
{
    if (rate <= 10.0f)
        mPlayRate = rate < 0.1f ? 0.1f : rate;
    else
        mPlayRate = 10.0f;
}

// Sends the runner back to the base, on their feet or diving.
cActionGoal12* cActionGoal12::ReturnToBase(const int& base, int kind, const float time)
{
    COORD3 point = GetBasePosition(base);
    point.y = 0.0f;
    StoreDestination(point);
    mTime = time;
    mMove = kMoveReturn;
    mReturnKind = kind;
    return this;
}

// Has the runner take a step further off the base.
cActionGoal12* cActionGoal12::StepOff(const COORD3& destination, const float time)
{
    SetGroundDestination(destination);
    mTime = time;
    mMove = kMoveStepOff;
    return this;
}

// Has the runner take a few steps more as the pitch is thrown.
cActionGoal12* cActionGoal12::TakeSecondaryLead(const COORD3& destination, const float time)
{
    SetGroundDestination(destination);
    mTime = time;
    mMove = kMoveSecondaryLead;
    return this;
}

// Has the runner take a step back towards the base.
cActionGoal12* cActionGoal12::StepBack(const COORD3& destination, const float time)
{
    SetGroundDestination(destination);
    mTime = time;
    mMove = kMoveStepBack;
    return this;
}

// Has the runner walk back to the lead after a pitch.
cActionGoal12* cActionGoal12::WalkBack(const COORD3& destination, const float time)
{
    SetGroundDestination(destination);
    mTime = time;
    mMove = kMoveWalkBack;
    return this;
}

// Whether the runner dives or slides back to the base.
bool cActionGoal12::IsDivingBack() const
{
    switch (mReturnKind) {
    case 4:
    case 5:
    case 6:
        return true;
    }
    return false;
}

// Notes where the move starts and works out how fast it has to play, then moves the runner until
// they have covered the distance, or about 71% of it (half of its square) for the moves that only
// shift the lead.
int cActionGoal12::Update(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    COORD3 position = player->GetGroundPosition();
    float now = player->mScene->GetFrameTime();
    if (mUnk0C <= 2) {
        mStart = player->GetGroundPosition();
        mStartHeading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
        mStartTime = now;
        mLengthSquared = FlatLengthSquared(Subtract(GetDestination(), mStart));
    }
    if (mUnk0C <= 1 && mTime > 0.0f) {
        player->SetPlayRate(-1.0f);
        cChooseTarget target(player);
        SelectMovement(player, &target, 1, -1.0f, 0, 0, 0);
        float time = target.mPlanTime;
        mPlayRate = time / mTime;
        mPlayRate = CLAMP(mPlayRate, 0.1f, 10.0f);
    }
    if (mPlayRate > 0.0f)
        player->SetPlayRate(mPlayRate);
    else
        player->SetPlayRate(-1.0f);
    if (node->mKindId == 0x7873C72B)
        mUnk70 = 1;
    float moved = FlatLengthSquared(Subtract(position, mStart));
    if (mMove >= kMoveStepOff && mMove <= kMoveWalkBack) {
        if (moved > mLengthSquared * 0.5f) {
            player->CompleteRunnerLead(mMove);
            return 2;
        }
    } else {
        if (moved > mLengthSquared) {
            player->CompleteRunnerLead(mMove);
            return 2;
        }
    }
    if (mUnk0C <= 1)
        SetChooserValues(player);
    switch (mMove) {
    case kMoveTurn:
        UpdateTurn(player);
        break;
    case kMoveStepOff:
    case kMoveSecondaryLead:
        UpdateLead(player);
        break;
    case kMoveStepBack:
    case kMoveWalkBack:
        UpdateStepBack(player);
        break;
    case kMoveReturn:
        UpdateReturn(player);
        break;
    }
    return 1;
}

// Turns the runner to the goal's direction.
void cActionGoal12::UpdateTurn(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (mUnk0C <= 2 && !mUnk70) {
        float heading = GetHeading(mDirection);
        player->Unk80244858(heading);
    }
    fn_80381E9C(node, 0x75027FEF, 0, 0);
    if (node->mKindId == 0x75027FEF)
        RaiseUnk0C(4);
}

// Moves the runner further off the base, facing the goal's direction.
void cActionGoal12::UpdateLead(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    unsigned int animation = GetAnimation(player, 0);
    if (mHasDestination)
        player->SetPos93C(GetDestination());
    else
        player->ClearPos93C();
    if (mUnk0C <= 2) {
        float heading = GetHeading(mDirection);
        player->Unk80244858(heading);
    }
    fn_80381E9C(node, animation, 0, 0);
    if (node->mKindId == animation)
        RaiseUnk0C(4);
}

// Moves the runner back towards the base, facing the goal's direction.
void cActionGoal12::UpdateStepBack(cPlayer* player)
{
    unsigned int animation = GetAnimation(player, 0);
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (mHasDestination)
        player->SetPos93C(GetDestination());
    else
        player->ClearPos93C();
    if (mUnk0C <= 2) {
        float heading = GetHeading(mDirection);
        player->Unk80244858(heading);
    }
    fn_80381E9C(node, animation, 0, 0);
    if (node->mKindId == animation)
        RaiseUnk0C(4);
}

// Sends the runner back to the base.
void cActionGoal12::UpdateReturn(cPlayer* player)
{
    unsigned int animation = GetAnimation(player, 0);
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (mUnk0C <= 2) {
        if (mHasDestination)
            player->SetPos93C(GetDestination());
        else
            player->ClearPos93C();
    }
    fn_80381E9C(node, animation, 0, 0);
    if (node->mKindId == animation)
        RaiseUnk0C(4);
}

// Tells the choosers which move it is: the length of a step off or back, or the way back to the
// base.
void cActionGoal12::SetChooserValues(cPlayer* player)
{
    switch (mMove) {
    case kMoveTurn:
        break;
    case kMoveStepOff:
    case kMoveStepBack:
        player->mRecord734.SetInUse(kValue11, 0);
        break;
    case kMoveSecondaryLead:
    case kMoveWalkBack: {
        int steps = 1;
        if (player->mSlot == 11)
            steps = 2;
        player->mRecord734.SetInUse(kValue11, steps);
        break;
    }
    case kMoveReturn:
        switch (mReturnKind) {
        case 1:
            player->mRecord734.SetValue(kValue24, 0.1f);
            break;
        case 2:
            player->mRecord734.SetValue(kValue24, 0.2f);
            break;
        case 3:
            player->mRecord734.SetValue(kValue24, 0.3f);
            break;
        case 4:
            player->mRecord734.SetValue(kValue24, 0.5f);
            break;
        case 5:
            player->mRecord734.SetValue(kValue24, 0.6f);
            break;
        case 6:
            player->mRecord734.SetValue(kValue24, 0.7f);
            break;
        }
        break;
    }
}

// Plans the move from where the plan is and puts the runner at its end. A turn faces along the line
// from the base to the destination, a lead or a step back across it, and a return keeps the way the
// runner faces.
void cActionGoal12::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                   COORD3* points, int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    float left = 0.0f;
    float heading;
    COORD3 base = kBasePositions[player->mTargetBase];
    SetChooserValues(player);
    switch (mMove) {
    case kMoveTurn:
        heading = GetHeading(Subtract(GetDestination(), base));
        target->Face(heading);
        left = PlanMove(player, target, event, time, points, selection, pointCount);
        target->SetAnimationCode(17);
        break;
    case kMoveStepOff:
        heading = GetHeading(Subtract(GetDestination(), base)) + 1.5707964f;
        target->Face(heading);
        left = PlanMove(player, target, event, time, points, selection, pointCount);
        if (time < 0.0f)
            target->PlaceAt(GetDestination());
        target->SetAnimationCode(17);
        break;
    case kMoveSecondaryLead:
        heading = GetHeading(Subtract(GetDestination(), base)) + 1.5707964f;
        target->Face(heading);
        left = PlanMove(player, target, event, time, points, selection, pointCount);
        target->SetAnimationCode(17);
        break;
    case kMoveStepBack:
        heading = GetHeading(Subtract(GetDestination(), base)) - 1.5707964f;
        target->Face(heading);
        left = PlanMove(player, target, event, time, points, selection, pointCount);
        if (time < 0.0f)
            target->PlaceAt(GetDestination());
        target->SetAnimationCode(18);
        break;
    case kMoveWalkBack:
        heading = GetHeading(Subtract(GetDestination(), base)) - 1.5707964f;
        target->Face(heading);
        left = PlanMove(player, target, event, time, points, selection, pointCount);
        target->SetAnimationCode(18);
        break;
    case kMoveReturn:
        left = PlanMove(player, target, event, time, points, selection, pointCount);
        if (time < 0.0f)
            target->PlaceAt(GetDestination());
        target->SetAnimationCode(18);
        break;
    }
    target->PlaceAt(GetDestination());
    target->mUnkD8 = 1;
}

// The animation for the move.
unsigned int cActionGoal12::GetAnimation(cPlayer*, cChooseTarget*)
{
    unsigned int animation = 0;
    switch (mMove) {
    case kMoveTurn:
        animation = 0x75027FEF;
        break;
    case kMoveStepOff:
        animation = 0x152396E5;
        break;
    case kMoveSecondaryLead:
        animation = 0xB6129A0D;
        break;
    case kMoveStepBack:
        animation = 0xB98F3D5B;
        break;
    case kMoveWalkBack:
        animation = 0x785EA583;
        break;
    case kMoveReturn:
        animation = IsDivingBack() ? 0x78B61236 : 0x2F10F625;
        break;
    }
    return animation;
}

// The animation event behind an event number, as this goal plays it.
unsigned int cActionGoal12::GetEventKey(int event)
{
    unsigned int key = 0;
    switch (event) {
    case 6:
        if (mMove == kMoveReturn)
            key = 0xCF4ABDEE;
        else
            key = lbl_806242B4;
        break;
    case 2:
        key = lbl_806242B4;
        break;
    }
    return key;
}

// Plays the move's animation in the plan: up to where it takes hold, then on to the event with the
// runner heading for the destination. Returns the seconds the second part took, or what was left of
// time when there is no second part.
float cActionGoal12::PlanMove(cPlayer* player, cChooseTarget* target, int event, float time,
                              COORD3* points, int* selection, int pointCount)
{
    float left = 0.0f;
    unsigned int key = GetEventKey(event);
    int flags = 0;
    unsigned int animation = GetAnimation(player, target);
    if (time >= 0.0f) {
        left = time - target->mPlanTime;
        if (left <= 0.0f) {
            target->EndAt(time);
            if (points) {
                for (int i = 0; i < pointCount; i++)
                    points[i] = target->GetPoint();
            }
            return 0.0f;
        }
        flags = 0x20;
    }
    float part = left;
    fn_80386188((cPlayerNode618*)player->mNodes618[0], target, animation, lbl_806242B0, &part,
                pointCount, selection, points, 0, 0, flags | 2);
    left -= part;
    target->AddPlanTime(part);
    if (time < 0.0f || (time >= 0.0f && left > 0.0001f)) {
        if (mHasDestination) {
            target->mPositionA4 = GetDestination();
            target->mFlags |= 0x10;
            flags |= 0x10;
        }
        fn_80386188((cPlayerNode618*)player->mNodes618[0], target, animation, key, &left,
                    pointCount, selection, points, 0, 0, flags | 0xA);
        target->mFlags &= ~0x10;
        target->AddPlanTime(left);
    }
    target->mUnkD8 = 1;
    return left;
}

// Whether another goal of this kind goes to the same place, as near as the player's allowance.
bool cActionGoal12::HasSameGoal(const cActionGoal12* other, cPlayer* player)
{
    if (other && other->mHasDestination && mHasDestination) {
        float range = player->GetMovementRange(mUnk40, 1);
        if (FlatDistanceSquared(other->GetDestination(), GetDestination()) < range)
            return true;
    }
    return false;
}
