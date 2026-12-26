// Reach selection uses the movement goal initialized by action kind 10. Retail names this file
// through the path referenced at 0x8028D174. Its extent inside animation_all is provisional.
// The random call's __LINE__ value is EA's, set with #line.
#include "common/assetmanager/skeletonnodes.h"
#include "common/animation/movegoal.h"
#include "common/animation/chooser.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/physics/ball.h"
#include "common/input/controllers.h"

extern "C" cTPScene* GetMovementRequestScene(cMovementRequest* request);
bool IsNearBase(const COORD3& position);
extern "C" unsigned int lbl_806242B4;

// How near a point a goal of each mode may be, squared, to count as being there.
float gArriveDistancesSquared[] = {
    FEET_SQUARED(12.9f), FEET_SQUARED(12.9f), FEET_SQUARED(10.8f), FEET_SQUARED(8.5f),
    FEET_SQUARED(10.9f), 0.0f, 0.0f, FEET_SQUARED(5.0f), FEET_SQUARED(5.0f), FEET_SQUARED(6.3f),
    FEET_SQUARED(7.0f), FEET_SQUARED(20.0f), FEET_SQUARED(18.6f), FEET_SQUARED(14.6f),
    FEET_SQUARED(14.2f), FEET_SQUARED(18.3f), FEET_SQUARED(20.0f), FEET_SQUARED(7.5f),
    FEET_SQUARED(14.5f), FEET_SQUARED(3.1f), FEET_SQUARED(5.0f), FEET_SQUARED(16.0f),
    FEET_SQUARED(5.0f), FEET_SQUARED(5.0f), FEET_SQUARED(5.0f), FEET_SQUARED(5.0f), 0.0f
};
int gPlanToDestination = 1;         // 0 to have a plan leave out the way to the goal's point

// Runs the player to the goal's point, or through its animation when there is no point, one frame at
// a time. Returns 1 while there is more to do, 2 when it is done and 3 when the way is blocked.
int cMoveGoal::Update(cPlayer* player)
{
    player->mChooserValues.SetValue(kValue12, GetPaceFraction());
    cTPScene* scene = player->mScene;
    cAnimationNode* node = player->mNodes618[0];
    float now = scene->GetFrameTime();
    cChooseContext* holder = scene->mBall->mAttachedPlayer;
    cPlayer* catcher = 0;
    if (holder)
        catcher = holder->GetPlayer();
    COORD3 position;
    float heading;
    GetStart(player, 0, &position, &heading, 0, 0, 0, 0);
    mDistanceSquared = 9999999.0f;
    if (mHasDestination)
        mDistanceSquared = FlatLengthSquared(Subtract(GetDestination(), position));
    float range = player->GetMovementRange(mUnk40, 1);
    if (mUnk0C <= 2) {
        if (player->mInt30 == 3) {
            int blocked = mFlag18;
            if (mSelectedMode == 16 || mSelectedMode == 14 || mSelectedMode == 15) {
                if (IsCatcherAtPlate(catcher))
                    mFlag18 = 1;
                else
                    mFlag18 = 0;
            }
            if (blocked != mFlag18)
                PrepareMovementSelection(player, 0);
        }
        int moving = NeedsMovementAnimation(player);
        if (moving) {
            int first = !mFlag21;
            MeasureWay(player, 0, first);
            if (!mFlag21) {
                ApplyReachMode(player, 0);
                mFlag21 = 1;
            }
        } else {
            mSelectedMode = mMode;
            PrepareMovementSelection(player, 0);
        }
        int ready = node->mKindId == 0x5B23BCCF;
        if (ready && (mSelectedMode == 24 || mSelectedMode == 22 || mSelectedMode == 23)) {
            float played = node->GetAnimationTime(0);
            if (played < 0.9f && mDistanceSquared > 3600.0f)
                return 1;
        } else if (!mHasDestination) {
            if (!moving)
                return 2;
        } else if (!moving || !CanStartAnimation(player)) {
            int result = UpdateReachMovement(player, moving);
            if (result != -1)
                return result;
        }
        if ((mSelectedMode == 2 || mSelectedMode == 22 || mSelectedMode == 23 || mSelectedMode == 24
             || mSelectedMode == 25)
            && mHasDirection) {
            float facing = Heading(mDirection);
            if (mHasDestination == 1) {
                float way = Heading(Subtract(GetDestination(), position));
                mTurn = AngleBetween(way, facing);
            } else {
                mTurn = AngleBetween(player->mNodes618[0]->GetHeading(), facing);
            }
            player->mChooserValues.SetValue(kValue19, mTurn);
        }
        RaiseUnk0C(3);
        unsigned int animation = GetAnimation(mSelectedMode, player->mNodes618[0]->mKindId);
        if (!mHasDestination || mFlag22)
            player->ClearPos93C();
        else
            player->SetPos93C(GetDestination());
        if (mFlag18 && holder) {
            cChooseCache& cache = gChooseCache;
            if (cache.Get(player, 0) != holder)
                cache.Remember(player, 1, &holder);
        }
        node->SetState(animation, false, 0);
        if (node->mKindId != animation)
            return 1;
    }
    if (mUnk0C <= 3)
        mStartTime = now;
    RaiseUnk0C(4);
    float rate = -1.0f;
    if (mHasArrivalTime) {
        float most = 1.5f;
        float left = mArrivalTime - now;
        if (left <= 0.0f) {
            rate = most;
        } else {
            unsigned int animation = player->mNodes618[0]->mKindId;
            unsigned int key = GetEventType(mEvent);
            float eventTime = 0.0f;
            cAnimationState state;
            state.mFlags = 0;
            node->PlayAhead(&state, animation, key, &eventTime, 0);
            if (eventTime > 0.0f) {
                rate = eventTime / left;
                rate = CLAMP(rate, 1.0f, most);
            }
        }
    }
    player->SetPlayRate(rate);
    if (TagRunner(player, mRunnerToTag))
        return 2;
    float elapsed = now - mStartTime;
    StartBaseDust(player, scene, elapsed);
    ShakeController(player, scene, elapsed);
    if (mDistanceSquared < range)
        return 2;
    if (elapsed > mTimeCache->GetTime(0) - 1.0f / 60.0f) {
        if (!mHasDestination)
            return 2;
        Reset();
        cGoalMovement* movement = mMovement;
        mUnk0C = 0;
        movement->ClearResult();
    }
    return 1;
}

// Raises dust as a runner slides at a base. It starts a third of the way between the first two marks
// of the slide's animation and stops a third of what is then left before the second.
void cMoveGoal::StartBaseDust(cPlayer* player, cTPScene*, float elapsed)
{
    if (!mFlag18 && IsAnimationCode14(player, 0)) {
        switch (mSelectedMode) {
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
            if (mHasDestination && !mFlag24 && elapsed > 0.0f) {
                unsigned int animation = player->mNodes618[0]->mKindId;
                float start = 0.0f;
                float end = 0.0f;
                MeasureFromStart(player, animation, 0xF4E8B1B9, &start, 0, 0, 0);
                MeasureFromStart(player, animation, 0xF4E8B1B9, &end, 0, 0, 1);
                start += (end - start) * 0.33f;
                end -= (end - start) * 0.33f;
                if (start > 0.0f
                    && (IsNearBase(player->GetGroundPosition()) || IsNearBase(GetDestination())))
                    player->StartDust(GetDestination(), start, end);
                mFlag24 = 1;
            }
            break;
        }
    }
}

// Shakes the controller of the user whose runner is sliding, for a quarter of the frames that the
// slide still takes.
void cMoveGoal::ShakeController(cPlayer* player, cTPScene* scene, float elapsed)
{
    if (scene->mMode == 1 || !mHasDestination || mFlag23)
        return;
    if (elapsed > 0.0f) {
        switch (mSelectedMode) {
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
            int controller =
                scene->GetControllerSlot(scene->mBackend->mGame.mState->GetBattingSide());
            if (controller != -1 && player == scene->mUnk700->mRunnerAI->GetSelectedRunner()) {
                int frames = (int)((mTimeCache->GetTime(0) - elapsed) * 60.0f);
                StartControllerRumble(controller, RUMBLE_GAME, frames / 4, 1.0f);
            }
            break;
        }
        mFlag23 = 1;
    }
}

// Whether the player has all but got to the point: for mode 3, within four feet of it and
// standing in one of these animations.
int cMoveGoal::IsFinished(cPlayer* player, cChooseTarget* target)
{
    if (mHasDestination && mMode == 3) {
        unsigned int kind = 0;
        COORD3 position = gZeroCoord3;
        GetStart(player, target, &position, 0, 0, 0, &kind, 0);
        float distance = FlatLengthSquared(Subtract(GetDestination(), position));
        if (distance < 2304.0f) {
            switch (kind) {
            case 0xA84A0C58:
            case 0x7942CA79:
            case 0x9FE2E6D1:
            case 0xF90D27A1:
            case 0xCA50EF74:
            case 0xFA52B1B5:
                return 1;
            }
        }
    }
    return 0;
}

// Whether the mode's animation can start now: it covers the ground that is left to within a foot, the
// player faces the point to within 45 degrees and would pass it by less than two feet, and they are
// not in an animation that has to end first.
bool cMoveGoal::CanStartAnimation(cPlayer* player)
{
    COORD3 reach = mTimeCache->GetPosition(0);
    const float margin = 12.0f;
    int within;
    if (reach.z < 0.0f)
        within = mDistanceAhead + margin > reach.z;
    else
        within = mDistanceSquared < (reach.z + margin) * (reach.z + margin);
    if (!within)
        return false;
    if (mMissSquared < 576.0f) {
        unsigned int kind = 0;
        float heading = 0.0f;
        COORD3 position = gZeroCoord3;
        GetStart(player, 0, &position, &heading, 0, 0, &kind, 0);
        if (mSelectedMode != 19 && mHasDestination) {
            float turn = AngleBetween(heading, HeadingTo(position, GetDestination()));
            if (Abs(turn) >= 0.7853982f) {
                mFlag21 = 0;
                return false;
            }
        }
        // The first five have to end first. Any other animation can go over into the mode's.
        switch (kind) {
        case 0x7133B4CB:
        case 0x97F6F9F4:
        case 0xC96D745B:
        case 0xDB410FF7:
        case 0xF469A7C1:
            break;
        case 0x232076BC:
        case 0x2D9F492A:
        case 0x3453C76B:
        case 0x44D39191:
        case 0x67A49CBA:
        case 0x858075AA:
        case 0xA713FF5B:
        case 0xCA0C5FC1:
        case 0xECC40882:
        default:
            if (!IsAnimationCode20To27(player, 0) && !IsAnimationCode28Or29(player, 0))
                return true;
            break;
        }
    }
    mFlag21 = 0;
    return false;
}

// The animation for a mode. Callers also give the animation the player is in, which is not read.
unsigned int cMoveGoal::GetAnimation(int mode, unsigned int)
{
    unsigned int animation = 0;
    switch (mode) {
    case 0:
        animation = 0xDB410FF7;
        break;
    case 1:
    case 20:
        animation = 0xF469A7C1;
        if (mFlag27)
            animation = 0x97F6F9F4;
        break;
    case 2:
        animation = 0x7C084C6C;
        break;
    case 22:
    case 23:
    case 24:
        animation = 0xA58E08AD;
        break;
    case 25:
        animation = 0x2E726971;
        break;
    case 3:
        animation = 0xA84A0C58;
        break;
    case 14:
    case 15:
    case 16:
        animation = 0xB227F91D;
        if (mFlag18)
            animation = 0xFAA6104C;
        break;
    case 4:
    case 9:
    case 19:
        animation = 0xFAA6104C;
        break;
    case 11:
    case 12:
    case 13:
        animation = 0xB227F91D;
        break;
    case 10:
        animation = 0x519E35F8;
        break;
    case 7:
    case 8:
        animation = 0x453DA560;
        break;
    case 17:
        animation = 0x1463E9BA;
        break;
    case 18:
        break;
    }
    return animation;
}

// Works out the mode's animation and gives the choosers and the time cache what they need to pick
// it: the way to turn, how fast the player runs and a few numbers that tell the modes apart.
void cMoveGoal::PrepareMovementSelection(cPlayer* player, cChooseTarget* target)
{
    if (mUnk0C <= 2) {
        if (player->mSlot == 1) {
            int free = 1;
            if (mUnk34 == kPaceJog)
                free = 0;
            player->mChooserValues.SetInUse(kValue48, free);
        }
        float heading;
        COORD3 position;
        unsigned int kind;
        GetStart(player, target, &position, &heading, 0, 0, &kind, 0);
        unsigned int asked = player->mNodes618[0]->mUnk83C;
        if (mFlag28)
            mFlag27 = 1;
        else
            mFlag27 = kind == 0x2D9F492A || asked == 0x2D9F492A;
        unsigned int animation = GetAnimation(mSelectedMode, kind);
        unsigned int event = GetEventType(5);
        mTimeCache->SetAnimation(animation, animation, event, 0);
        mTimeCache->ClearParameters();
        if (mRunRate == -1000.0f)
            mRunRate = player->GetRunRate(mUnk38);
        float way = 0.0f;
        float facing = 0.0f;
        if (mHasDestination)
            way = Heading(Subtract(GetDestination(), position));
        else
            way = heading;
        if (mHasDirection) {
            facing = Heading(mDirection);
            mTurn = AngleBetween(way, facing);
        } else {
            mTurn = 0.0f;
        }
        mTimeCache->AddParameter(mTurn, 3.1415927f, -3.1415927f);
        mTimeCache->AddParameter(mRunRate, 393.7008f, 0.0f);
        player->mChooserValues.SetValue(kValue19, mTurn);
        player->mChooserValues.SetValue(kValue23, mRunRate);
        if (mFlag18 && !target)
            RollReach(player, player->mScene);
        int home = mBase == BASE_HOME;
        player->mChooserValues.SetInUse(kValue30, home);
        mTimeCache->AddParameter(home);
        switch (mSelectedMode) {
        case 0:
        case 1:
        case 20:
            mTimeCache->AddParameter(0);
            break;
        case 3:
            // The same value as above.
            player->mChooserValues.SetValue(kValue19, mTurn);
            break;
        case 14:
            player->mChooserValues.SetInUse(kValue21, 6);
            mTimeCache->AddParameter(4);
            if (mFlag18) {
                if (mFlag17) {
                    player->mChooserValues.SetInUse(kValue20, 9);
                    mTimeCache->AddParameter(13);
                } else {
                    player->mChooserValues.SetInUse(kValue20, 10);
                    mTimeCache->AddParameter(14);
                }
            }
            break;
        case 15:
            player->mChooserValues.SetInUse(kValue21, 8);
            mTimeCache->AddParameter(5);
            if (mFlag18) {
                if (mFlag17) {
                    player->mChooserValues.SetInUse(kValue20, 9);
                    mTimeCache->AddParameter(13);
                } else {
                    player->mChooserValues.SetInUse(kValue20, 10);
                    mTimeCache->AddParameter(14);
                }
            }
            break;
        case 16:
            player->mChooserValues.SetInUse(kValue21, 10);
            mTimeCache->AddParameter(6);
            if (mFlag18) {
                if (mFlag17) {
                    player->mChooserValues.SetInUse(kValue20, 9);
                    mTimeCache->AddParameter(13);
                } else {
                    player->mChooserValues.SetInUse(kValue20, 10);
                    mTimeCache->AddParameter(14);
                }
            }
            break;
        case 11:
            player->mChooserValues.SetInUse(kValue21, 0);
            mTimeCache->AddParameter(1);
            break;
        case 12:
            player->mChooserValues.SetInUse(kValue21, 2);
            mTimeCache->AddParameter(2);
            break;
        case 13:
            player->mChooserValues.SetInUse(kValue21, 4);
            mTimeCache->AddParameter(3);
            break;
        case 10:
            break;
        case 9:
            player->mChooserValues.SetValue(kValue23, mRunRate);
            player->mChooserValues.SetInUse(kValue20, 0);
            mTimeCache->AddParameter(7);
            break;
        case 4:
            player->mChooserValues.SetValue(kValue23, mRunRate);
            player->mChooserValues.SetInUse(kValue20, 1);
            mTimeCache->AddParameter(8);
            break;
        case 19:
            if (mDistanceAhead < -24.0f) {
                player->mChooserValues.SetInUse(kValue20, 2);
                player->mChooserValues.SetInUse(kValue25, 3);
                mTimeCache->AddParameter(9);
            } else if (mDistanceAhead < -12.0f) {
                player->mChooserValues.SetInUse(kValue20, 2);
                player->mChooserValues.SetInUse(kValue25, 2);
                mTimeCache->AddParameter(10);
            } else if (mDistanceAhead > 24.0f) {
                player->mChooserValues.SetInUse(kValue20, 2);
                player->mChooserValues.SetInUse(kValue25, 0);
                mTimeCache->AddParameter(11);
            } else {
                player->mChooserValues.SetInUse(kValue20, 2);
                player->mChooserValues.SetInUse(kValue25, 1);
                mTimeCache->AddParameter(12);
            }
            break;
        case 7:
            player->mChooserValues.SetInUse(kValue20, 5);
            mTimeCache->AddParameter(15);
            break;
        case 8:
            player->mChooserValues.SetInUse(kValue20, 6);
            mTimeCache->AddParameter(16);
            break;
        case 2:
            mTimeCache->AddParameter(17);
            break;
        case 22:
            player->mChooserValues.SetInUse(kValue44, 0);
            mTimeCache->AddParameter(18);
            break;
        case 23:
            player->mChooserValues.SetInUse(kValue44, 1);
            mTimeCache->AddParameter(19);
            break;
        case 24:
            mTimeCache->AddParameter(20);
            player->mChooserValues.SetInUse(kValue44, 2);
            break;
        case 25:
            mTimeCache->AddParameter(21);
            break;
        case 17:
        case 18:
            mTimeCache->AddParameter(22);
            break;
        }
    }
}

// Evaluates the holder-dependent reach option once for this goal.
void cMoveGoal::RollReach(cPlayer*, cTPScene* scene) {
    if (!mFlag16) {
        cChooseContext* holder = scene->mBall->mAttachedPlayer;
        if (holder) {
            float threshold = 0.8f + holder->GetPlayer()->mFielding * 0.18f;
#line 1361 "C:/mvp2004/source/common/animation/goals/reachgoal.cpp"
            if (GetMovementRequestScene(this)->RandomFloat(1.0f, __FILE__, __LINE__) > threshold)
                mFlag17 = 1;
        }
        mFlag16 = 1;
    }
}

// Measures the way to the goal's point: how far it is, how far ahead of the player, and by how much
// they would miss it running straight on. The last argument, set the first time, is not read.
void cMoveGoal::MeasureWay(cPlayer* player, cChooseTarget* target, int)
{
    if (mHasDestination) {
        float heading;
        COORD3 position;
        GetStart(player, target, &position, &heading, 0, 0, 0, 0);
        COORD3 way = Subtract(GetDestination(), position);
        mDistanceSquared = GroundLengthSquared(way);
        way.y = 0.0f;
        COORD3 ahead = HeadingDirection(heading);
        mDistanceAhead = DotProduct(ahead, way);
        mMissSquared = FlatLengthSquared(
            Subtract(GetDestination(), Add(position, Scale(Normalize(ahead), mDistanceAhead))));
    }
}

// Changes the mode to one that suits the distance: a mode whose animation covers more ground than
// there is left gives way to one of the short moves, 0, 19 or 20.
int cMoveGoal::AdjustReachMode(int mode, cPlayer* player, cChooseTarget* target)
{
    if (player->mNodes618[0]->mKindId == 0x5B23BCCF) {
        if (mSelectedMode == 2) {
            if (mDistanceSquared < 32400.0f)
                return 24;
        } else if (!mHasDestination) {
            return 25;
        }
    }
    if (!mHasDestination || mode == 3 || mode == 10 || mode == 22 || mode == 23)
        return mode;
    float reach = mTimeCache->GetPosition(0).z;
    unsigned int kind = 0;
    GetStart(player, target, 0, 0, 0, 0, &kind, 0);
    float distance = Sqrt(mDistanceSquared);
    const float near = 3600.0f;
    if (mMissSquared < near)
        distance = mDistanceAhead;
    if (distance > reach - 12.0f)
        return mode;
    if (mode != 0 && mode != 20) {
        unsigned int animation = GetAnimation(0, kind);
        unsigned int key = GetEventType(5);
        mTimeCache->SetAnimation(animation, animation, key, 0);
        reach = mTimeCache->GetPosition(0).z;
        if (distance > reach - 12.0f)
            return 0;
    }
    int slot = player->mSlot;
    if (slot >= kSlotBatter) {
        if (slot <= kSlotRunnerThird) {
            if (mode != 0 && mode != 20) {
                unsigned int animation = GetAnimation(20, kind);
                unsigned int key = GetEventType(5);
                mTimeCache->SetAnimation(animation, animation, key, 0);
                reach = mTimeCache->GetPosition(0).z;
                if (distance > reach - 12.0f)
                    return 20;
            }
            return 19;
        }
    }
    if (!mFlag27) {
        unsigned int animation = GetAnimation(20, kind);
        unsigned int key = GetEventType(5);
        mTimeCache->SetAnimation(animation, animation, key, 0);
        reach = mTimeCache->GetPosition(0).z;
        if (distance > reach - 12.0f) {
            mFlag28 = 0;
        } else {
            mFlag27 = 1;
            mFlag28 = 1;
        }
    }
    return 20;
}

// Prepares the reach mode and repeats selection if the resulting mode changed.
void cMoveGoal::ApplyReachMode(cPlayer* player, cChooseTarget* target) {
    if (mFlag15)
        mMode = ChooseReachModeFromFieldPosition(player);

    int mode = mMode;
    if ((unsigned int)mode <= 1) {
        if (mMovement->mUnk0C > 1 && mMovement->mMode == kModeJog)
            mode = 20;
        if (mHasArrivalTime)
            mode = 20;
    }

    mSelectedMode = mode;
    PrepareMovementSelection(player, target);
    mSelectedMode = AdjustReachMode(mode, player, target);
    if (mSelectedMode != mode)
        PrepareMovementSelection(player, target);
    player->SetMoveId(mSelectedMode);
}

// Picks mode 7 or 8 by the side of the line from third base through home plate that the team's
// dugout is on.
int cMoveGoal::ChooseReachModeFromFieldPosition(cPlayer* player)
{
    COORD3 dugout = player->mScene->mStadium->GetDugoutEntrance(player->mInt708);
    COORD3 toDugout = Subtract(dugout, kBasePositions[BASE_HOME]);
    COORD3 line = Subtract(kBasePositions[BASE_HOME], kBasePositions[BASE_THIRD]);
    COORD3 side = CrossProduct(line, toDugout);
    return side.y <= 0.0f ? 8 : 7;
}

// Whether the catcher waits at home plate, within 2.25 feet of a spot 20 inches to its side. Whether
// they face across the plate is worked out as well, but does not count.
int cMoveGoal::IsCatcherAtPlate(cPlayer* catcher)
{
    if (catcher && catcher->mSlot == 1) {
        float side = 20.0f;
        float reach = 2.25f;
        int facing = Abs(AngleBetween(catcher->mNodes618[0]->GetHeading(), 1.5707964f)) < 0.7853982f;
        COORD3 position = catcher->GetPosition();
        COORD3 plate = GetBasePosition(BASE_HOME);
        plate.x += side;
        if ((plate.x - position.x) * (plate.x - position.x)
                + (plate.z - position.z) * (plate.z - position.z)
            < reach * 12.0f * (reach * 12.0f))
            return 1;
    }
    return 0;
}

// Plans where and when the goal's event finds the player. A run is planned by the goal's movement,
// and the first plan that gets to the point is kept, so that later ones end there as well.
void cMoveGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                               COORD3* points, int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    float now = player->mScene->GetFrameTime();
    cAnimationNode* node = player->mNodes618[0];
    int planned = 0;
    unsigned int kind = 0;
    COORD3 start = gZeroCoord3;
    GetStart(player, target, &start, 0, 0, 0, &kind, 0);
    if (mSelectedMode == 26) {
        MeasureWay(player, target, 0);
        ApplyReachMode(player, target);
    }
    if (time < 0.0f) {
        if (mHasDestination && mUnk0C <= 2) {
            COORD3 point = target->GetPoint();
            COORD3 destination = GetDestination();
            COORD3 way = Subtract(destination, point);
            COORD3 reach = mTimeCache->GetPosition(0);
            float distance = FlatLength(way) - reach.z;
            distance = MAX(distance, 0.0f);
            float speed = mMovement->LimitSpeed(player, -1.0f, target);
            float runTime = distance / speed;
            target->PlaceAt(Subtract(GetDestination(), Scale(Normalize(way), reach.z)));
            target->Face(Heading(way));
            target->SetAnimationCode(9);
            target->SetPlanTime(runTime);
            target->mFlags |= cAnimationState::kHasTransform;
        }
    } else if (mHasDestination && mUnk0C <= 2) {
        int arrived = 0;
        mFlag31 = 0;
        if (!mMovement->mHasDestination)
            PrepareReachDestination(player);
        planned = 1;
        cChooseTarget plan;
        plan.Set(target);
        mMovement->SelectMovement(player, &plan, 1, time, points, selection, pointCount);
        float left = FlatLengthSquared(Subtract(plan.GetPoint(), GetDestination()));
        COORD3 reach = mTimeCache->GetPosition(0);
        if (left < GroundLengthSquared(reach))
            arrived = 1;
        if (mFlag30 && arrived) {
            if (mPlanTime - now >= 0.0f) {
                target->PlaceAt(mPlanPosition);
                target->Face(mPlanHeading);
                target->SetPlanTime(mPlanTime - now);
            }
        } else {
            target->Set(&plan);
            if (arrived) {
                mPlanPosition = target->GetPoint();
                mPlanHeading = target->GetAngle();
                mPlanTime = target->mPlanTime + now;
                mFlag30 = 1;
            }
        }
    } else if (!mFlag31) {
        mFlag31 = 1;
        mHasOffset = 0;
    }
    unsigned int animation = GetAnimation(mSelectedMode, kind);
    unsigned int key = GetEventType(event);
    if (mAction->mSkip && kind != animation) {
        if (points) {
            for (int i = 0; i < pointCount; i++)
                points[i] = start;
        }
        target->mUnkD8 = 1;
        return;
    }
    float left = 0.0f;
    if (mHasDestination && gPlanToDestination) {
        float distance = FlatLengthSquared(Subtract(target->GetPoint(), GetDestination()));
        if (distance == 0.0f) {
            if (points && !planned) {
                for (int i = 0; i < pointCount; i++)
                    points[i] = target->GetPoint();
            }
            if (time >= 0.0f) {
                left = time - target->mPlanTime;
                if (left <= 0.0f) {
                    target->EndAt(time);
                    return;
                }
            }
            target->mUnkD8 = 1;
            target->AddPlanTime(left);
            return;
        }
    }
    int flags = 0;
    if (time >= 0.0f) {
        left = time - target->mPlanTime;
        if (left <= 0.0f) {
            target->EndAt(time);
            if (points && !planned) {
                for (int i = 0; i < pointCount; i++)
                    points[i] = target->GetPoint();
            }
            return;
        }
        flags = 0x20;
    }
    if (points) {
        float part = left;
        node->PlayAhead(target, animation, lbl_806242B0, &part, pointCount, selection, points, 0, 0,
                        flags | 2);
        left -= part;
        target->AddPlanTime(part);
        if (time < 0.0f || (time >= 0.0f && left > 0.0001f)) {
            if (mHasDestination) {
                target->mPositionA4 = GetDestination();
                target->mFlags |= 0x10;
                flags |= 0x10;
            }
            target->mChoice.mFit.mHasOffset = mHasOffset;
            target->mChoice.mFit.mOffset = mOffset;
            target->mChoice.mFit.mOffsetStart = mOffsetStart;
            target->mChoice.mFit.mOffsetEnd = mOffsetEnd;
            int placed = selection[1] == gNoNode;
            node->PlayAhead(target, animation, key, &left, pointCount, selection, points, 0, 0,
                            flags | 0xA);
            mHasOffset = target->mChoice.mFit.mHasOffset;
            mOffset = target->mChoice.mFit.mOffset;
            mOffsetStart = target->mChoice.mFit.mOffsetStart;
            mOffsetEnd = target->mChoice.mFit.mOffsetEnd;
            target->mFlags &= ~0x10;
            if (placed && selection[1] == gNoNode) {
                points[0] = target->GetPoint();
                points[1] = gZeroCoord3;
                points[1].y = -1000.0f;
            }
        }
    } else {
        node->PlayAhead(target, animation, key, &left, flags | 2);
    }
    // Without a time to stop at, the plan ends on the goal's point.
    bool openEnded = time < 0.0f;
    if (openEnded && mHasDestination)
        target->PlaceAt(GetDestination());
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
}

// Chooses the animation event type for the reach mode. Other modes leave it unspecified.
unsigned int cMoveGoal::GetEventType(int mode) {
    enum {
        TOUCH_BASE_EVENT = 0x8BF0ACA6,
        COLLISION_SYNC_EVENT = 0xA5422C1B
    };
    unsigned int type = 0;
    switch (mode) {
    case 2:
        type = lbl_806242B4;
        break;
    case 5:
        type = TOUCH_BASE_EVENT;
        break;
    case 7:
        type = COLLISION_SYNC_EVENT;
        break;
    }
    return type;
}

// Checks whether the player's current animation needs the reach movement path.
bool cMoveGoal::NeedsMovementAnimation(cPlayer* player) {
    return IsRunningAnimation(player, 0);
}

// Hands the goal's point, direction and setup on to its movement, which does the running. A time to
// arrive by is less the time the mode's animation takes.
void cMoveGoal::PrepareReachDestination(cPlayer* player)
{
    mMovement->SetDestination(GetDestination());
    if (mHasDirection && mSelectedMode != 2 && mSelectedMode != 22 && mSelectedMode != 23
        && mSelectedMode != 24 && mSelectedMode != 25)
        mMovement->SetDirection(GetDirection());
    mMovement->mRunnerToTag = mRunnerToTag;
    PassUnk38(mUnk38);
    PassUnk34(mUnk34);
    PassUnk40(10);
    PassFlag13(mFlag26);
    if (mHasArrivalTime) {
        float left = mArrivalTime - mTimeCache->GetTime(0);
        mMovement->SetTimeToArrive(left);
        float rate = player->mFloat724;
        if (mUsesRunRate)
            rate = player->GetRunRate(mUnk38);
        mMovement->SetUnk78(rate);
    }
    if (mFlag14) {
        mMovement->mExtraModes = kModeJog;
        PassFlag12(mFlag13);
    }
}

// Updates the embedded movement and maps its selection to the reach path's status.
int cMoveGoal::UpdateReachMovement(cPlayer* player, int preserveSelection) {
    if (!mMovement->mHasDestination)
        PrepareReachDestination(player);

    int selection = mMovement->Update(player);
    int status = -1;
    switch (selection) {
    case 0:
    case 2:
        status = preserveSelection ? -1 : 2;
        break;
    case 3:
        status = 3;
        break;
    case 1:
        status = 1;
        break;
    }
    return status;
}

// Whether another goal of this kind asks for the same: the same mode when neither has a point,
// otherwise a point as near as the player's allowance, and the same way of getting there unless the
// player is all but there. This goal takes over the other's time to arrive.
bool cMoveGoal::HasSameGoal(const cMoveGoal* other, cPlayer* player)
{
    if (!other)
        return false;
    if (!mHasDestination) {
        if (!other->mHasDestination)
            return mMode == other->GetMode();
        return false;
    }
    int otherSetup = other->mUnk38 == kPaceAllOut ? kPaceSprint : other->mUnk38;
    int setup = mUnk38 == kPaceAllOut ? kPaceSprint : mUnk38;
    if (otherSetup != setup)
        return false;
    float range = player->GetMovementRange(mUnk40, 1);
    if (!other->mHasDestination)
        return false;
    if (GroundLengthSquared(Subtract(GetDestination(), other->GetDestination())) < range) {
        if (mUnk0C <= 2 || mAction->mSkip) {
            if (IsAnimationCode9Or11(player, 0)) {
                COORD3 position = player->GetPosition();
                float distance = GroundLengthSquared(Subtract(position, GetDestination()));
                if (distance < gArriveDistancesSquared[mMode]) {
                    if (other->mHasArrivalTime) {
                        mArrivalTime = other->mArrivalTime;
                        mHasArrivalTime = 1;
                    }
                    return true;
                }
            }
            if (mMode != other->GetMode())
                return false;
            if (other->mHasDirection && mHasDirection
                && Abs(AngleBetween(Heading(other->mDirection), Heading(mDirection)))
                    >= 3.141593f / 12.0f)
                return false;
        }
        if (other->mHasArrivalTime) {
            mArrivalTime = other->mArrivalTime;
            mHasArrivalTime = 1;
        }
        return true;
    }
    return false;
}
