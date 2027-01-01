#include "common/animation/actiongoal5.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/animationmarkers.h"
#include "common/animation/chooser.h"

extern "C" cPlayer* GetMovementRequestOwner(const cMovementRequest* request);
extern "C" cTPScene* GetMovementRequestScene(cMovementRequest* request);

// Restores the default fielding selection before the action's parameters arrive.
void cThrowGoal::Reset()
{
    mEvent = 3;
    mAnimation = ANIM_THROW_UNKNOWN;
    mReceiver = 0;
    mRunner = 0;
    mInjuryKind = 0;
    mPlaysOnlyAnimation = 0;
}

// Supplies the fielding point for the animation selection.
cThrowGoal* cThrowGoal::SetDestination(COORD3 destination)
{
    StoreDestination(destination);
    return this;
}

// Supplies the other player's state for the two-player fielding option.
void cThrowGoal::SetTargetPlayer(cPlayer* player)
{
    mRunner = player;
}

// Sets the selector used when choosing the fielding animation.
cThrowGoal* cThrowGoal::SelectAnimation(int animation)
{
    mAnimation = animation;
    return this;
}

// Runs the throw. A player marked at +0x570 plays one animation of its own instead when the goal
// asks for it.
int cThrowGoal::Update(cPlayer* player)
{
    if (player->mInt98 == 1 && mPlaysOnlyAnimation == 1)
        return UpdateAnimationC331A6BF(player);
    return PlayThrow(player, GetThrowAnimation(mAnimation));
}

// Sets how fast the throw plays. One over a runner who slides at the thrower is timed so that they
// jump as the runner gets there; when even three times its speed is too slow, the runner takes them
// down in the middle of it.
void cThrowGoal::SetPlayRate(cPlayer* player)
{
    if (mAnimation == ANIM_THROW_PIVOT_JUMP || mAnimation == ANIM_THROW_JUMP) {
        cChooseTarget state;
        float arrival = 0.0f;
        mRunner->mActions->PredictEvent(7, &arrival, 0, 0, 0);
        if (IsAnimationCode20(player, 0) == true
            && player->mPosition.x < kBasePositions[BASE_SECOND].x) {
            const float early = 0.17f;
            arrival -= early;
        }
        unsigned int animation = 0;
        switch (mAnimation) {
        case ANIM_THROW_PIVOT_JUMP:
            animation = 0xF951234A;
            break;
        case ANIM_THROW_JUMP:
            animation = 0xB88DC566;
            break;
        }
        float time = 0.0f;
        state.Set(player);
        cAnimationState* start = &state;
        player->mNodes618[0]->PlayAhead(start, animation, 0xA5422C1B, &time, 0);
        // Set again below, before it is used.
        float rate = 1.0f;
        const float mostPivot = 1.7f;
        const float mostJump = 1.9f;
        const float mostHit = 1.6f;
        const float leastHit = 0.5f;
        const float tooFast = 3.0f;
        float most = 1.0f;
        float least = 0.0f;
        switch (mAnimation) {
        case ANIM_THROW_PIVOT_JUMP:
            most = mostPivot;
            break;
        case ANIM_THROW_JUMP:
            most = mostJump;
            break;
        }
        rate = arrival > 0.0f ? time / arrival : 99.0f;
        if (rate > tooFast) {
            cSlideEvent slide;
            slide.mThrower = player;
            mAnimation = ANIM_THROW_TAKEN_DOWN;
            slide.SetIsThrown(0);
            RaiseEvent(&GetMovementRequestScene(this)->mSceneEventNode, slide.mCode, &slide, 0, 0);
            float hitTime = 0.0f;
            state.Set(player);
            player->mNodes618[0]->PlayAhead(start, 0xF1977099, 0x6A552F40, &hitTime, 0);
            most = mostHit;
            least = leastHit;
            rate = arrival > 0.0f ? hitTime / arrival : most;
        }
        rate = CLAMP(rate, least, most);
        player->mChooserValues.SetValue(kValue09, rate);
    } else if (mAnimation != 29) {
        player->mChooserValues.SetValue(kValue09, -1.0f);
    }
}

// Plays the throw. The thrower looks at the target from a fifth of a second in. Returns 0 once
// somebody else has the ball or it is in the air.
int cThrowGoal::PlayThrow(cPlayer* player, unsigned int animation)
{
    cTPScene* scene = player->mScene;
    cAnimationNode* node = player->mNodes618[0];
    float now = scene->GetFrameTime();
    cBallActor* ball = scene->mBall;
    if (ball->IsLooseInHand())
        return 1;
    if (mStage <= 3)
        SetThrowValues(player, 0, 0);
    if (mStage <= 2) {
        mStartHeading = player->mNodes618[0]->GetHeading();
        SetPlayRate(player);
        // Not used: the throw asked for plays even when the runner takes the thrower down.
        unsigned int changed = GetThrowAnimation(mAnimation);
    } else if (mAnimation == ANIM_THROW_TAKEN_DOWN) {
        player->SetThrowReceiver(0);
    }
    if (mStage <= 1)
        mStartTime = now;
    if (now > mStartTime + 0.2f && !ball->IsLooseInHand()) {
        if (mReceiver) {
            player->LookAt(mReceiver, 0.2f, 0, 0);
            player->SetWatchingBall(1);
        } else if (mHasDestination) {
            player->LookAt(GetDestination(), 0.2f, 0);
            player->SetWatchingBall(1);
        }
    }
    RaiseStage(3);
    unsigned int kind = node->mKindId;
    if (!node->GetPreviousAnimationKind())
        node->SetState(animation, false, 0);
    if (kind != animation && kind != 0xC4FBE281) {
        mStartHeading = player->mNodes618[0]->GetHeading();
        return 1;
    }
    RaiseStage(4);
    // The ball is there: it has been used above.
    if (ball && ball->mAttachedPlayer != player)
        return 0;
    return 1;
}

// Plays that animation. Done, with the player's mark taken off, once nothing is left of the one
// before it.
int cThrowGoal::UpdateAnimationC331A6BF(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    node->SetState(0xC331A6BF, false, 0);
    if (node->mKindId == 0xC331A6BF && !node->GetPreviousAnimationKind()) {
        player->mInt98 = 0;
        return 0;
    }
    return 1;
}

// The way the ball goes, from where the thrower is or will be to a point. When the throw is played,
// and not only planned, some of the throws count from eight feet ahead of the thrower.
float cThrowGoal::GetThrowHeading(cPlayer* player, COORD3 destination, cChooseTarget* target,
                                       int planned)
{
    COORD3 position = gZeroCoord3;
    float heading = 0.0f;
    GetStart(player, target, &position, &heading, 0, 0, 0, 0);
    if (!planned) {
        switch (mAnimation) {
        case 6:
        case 7:
        case 11:
        case 13:
            float ahead = 8.0f * 12.0f;
            AddTo(position, Scale(HeadingDirection(heading), ahead));
            break;
        }
    }
    float throwHeading = HeadingTo(position, destination);
    return throwHeading;
}

// How hard the throw is to make for a player.
int cThrowGoal::GetThrowDifficulty(cPlayer* player)
{
    return GetThrowDifficultyForPlayer(player);
}

// How hard the throw is to make: 1 to 3 from the animation, or 0. Throw 6 is easier within 60 degrees
// of the way the player faces, and any throw is harder to more than 100 degrees from it.
int cThrowGoal::GetThrowDifficultyForPlayer(cPlayer* player)
{
    int read = -1;
    int difficulty = 0;
    ReadThrow(0, &read);
    if (read >= 0.0f)
        difficulty = read;
    if (difficulty >= 1 && difficulty <= 3) {
        float turn = AngleBetween(GetHeading(Subtract(GetDestination(), player->GetPosition())),
                                  player->mNodes618[0]->GetHeading());
        if (Abs(turn) < 60.0f * (3.141593f / 180.0f) && mAnimation == 6)
            difficulty--;
        if (Abs(turn) > 100.0f * (3.141593f / 180.0f))
            difficulty++;
    }
    return difficulty;
}

// How fast the ball is thrown, in miles an hour: 60 when the animation does not say.
float cThrowGoal::GetThrowSpeed()
{
    float speed = 60.0f;
    float read = -1.0f;
    ReadThrow(&read, 0);
    if (read >= 0.0f)
        speed = read;
    return speed;
}

// Plans the throw up to the event; for a player who is still throwing, what comes between two throws
// is played first. Gives the points the player passes, and moves the target on to where and when it
// ends.
void cThrowGoal::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                     COORD3* points, int* selection, int pointCount)
{
    if (event == 1)
        event = mEvent;
    int flags = 0;
    unsigned int animation = GetThrowAnimation(mAnimation);
    unsigned int key = GetEventKey(event);
    SetThrowValues(player, target, 1);
    cAnimationNode* node = player->mNodes618[0];
    float left = 0.0f;
    if (mStage <= 2 && IsAnimationCode28Or29(player, target)) {
        node->PlayAhead(target, 0xC331A6BF, gStartEvent, &left, pointCount, selection, points, 0,
                        0, cAnimationNode::kMoveState);
        target->AddPlanTime(left);
    }
    if (time >= 0.0f) {
        left = time - target->mPlanTime;
        if (left <= 0.0f) {
            target->EndAt(time);
            return;
        }
        flags = cAnimationNode::kLimitTime;
    }
    if (points) {
        bool isGlove = selection[1] == gNoNode;
        node->PlayAhead(target, animation, key, &left, pointCount, selection, points, 0, 0,
                        flags | cAnimationNode::kMoveState);
        if (isGlove && selection[1] == gNoNode) {
            points[0] = target->GetPoint();
            points[1] = gZeroCoord3;
            points[1].y = -1000.0f;
        }
    } else {
        node->PlayAhead(target, animation, key, &left, flags | cAnimationNode::kMoveState);
    }
    target->AddPlanTime(left);
    switch (mAnimation) {
    case 2:
    case 3:
    case 6:
    case 7:
    case 11:
    case 13:
    case 28:
        target->SetAnimationCode(29);
        // EA's bug: there is no break, so code 29 is never kept.
    default:
        target->SetAnimationCode(28);
        break;
    }
    target->mUnkD8 = 1;
}

// Reads how hard and how fast the ball is thrown from the throw's animation, at the moment it is let
// go. Either may be 0.
void cThrowGoal::ReadThrow(float* speed, int* difficulty)
{
    if (mAnimation == ANIM_THROW_TAKEN_DOWN) {
        // EA goes on from here, and the values of the animation take their place.
        if (speed)
            *speed = 0.0f;
        if (difficulty)
            *difficulty = 0;
    }
    cPlayer* player = GetMovementRequestOwner(this);
    unsigned int animation = GetThrowAnimation(mAnimation);
    unsigned int key = GetEventKey(mEvent);
    player->mChooserValues.UsePlan();
    SetThrowValues(player, 0, 1);
    cAnimationState state;
    cAnimationEvent* event;
    float left = 0.0f;
    state.mFlags = 0;
    int result = player->mNodes618[0]->PlayAhead(&state, animation, key, &left, 0, 0, 0, 0, &event,
                                                 0);
    if (!(result & cAnimationNode::kNoEvent)) {
        cReleaseBall* release = (cReleaseBall*)event;
        if (speed)
            *speed = release->GetThrowSpeedMPH();
        if (difficulty)
            *difficulty = release->GetThrowDifficulty();
    }
    player->mChooserValues.Restore();
}

// The animation of a throw, by its number; 0 for the numbers that have none.
unsigned int cThrowGoal::GetThrowAnimation(int style)
{
    unsigned int animation = 0;
    switch (style) {
    case ANIM_THROW_UNKNOWN:
        break;
    case 2:
        animation = 0x3CB4E440;
        break;
    case 3:
        animation = 0xDB07F9E2;
        break;
    case 4:
        animation = 0xA1BE7E8B;
        break;
    case 5:
        animation = 0xC6D1F6CD;
        break;
    case 6:
        animation = 0x6ED777BA;
        break;
    case 7:
        animation = 0x75D8282C;
        break;
    case 8:
        animation = 0xFDBC7097;
        break;
    case 9:
        animation = 0xDB1EA395;
        break;
    case 10:
        animation = 0xBAA6A49C;
        break;
    case 11:
        animation = 0x9F158777;
        break;
    case 16:
        animation = 0xF0BD397B;
        break;
    case 17:
        animation = 0x79FC6B13;
        break;
    case 19:
        animation = 0xD78C3087;
        break;
    case 18:
        animation = 0x7AF90F46;
        break;
    case 20:
        animation = 0x60605AAC;
        break;
    case 22:
        animation = 0xE039EB20;
        break;
    case 21:
        animation = 0xD322191F;
        break;
    case ANIM_THROW_PIVOT_JUMP:
        animation = 0xF951234A;
        break;
    case ANIM_THROW_JUMP:
        animation = 0xB88DC566;
        break;
    case ANIM_THROW_TAKEN_DOWN:
        animation = 0xF1977099;
        break;
    case 26:
        animation = 0x0C1AEC03;
        break;
    case 27:
        animation = 0x313F6F12;
        break;
    case 30:
        animation = 0x7A4EF4D1;
        break;
    case 12:
        animation = 0xF69F4563;
        break;
    case 13:
        animation = 0x27A12553;
        break;
    case 28:
        animation = 0xABED4526;
        break;
    case 29:
        animation = 0xAADBF77D;
        break;
    }
    return animation;
}

// The animation event behind an event number, as a throw plays it. Event 3 lets go of the ball.
unsigned int cThrowGoal::GetEventKey(int event)
{
    unsigned int key = 0;
    switch (event) {
    case 2:
        key = gEndEvent;
        break;
    case 3:
        key = 0x2F71A764;
        break;
    }
    return key;
}

// Fills the numbers the throw's animation is picked and turned by: how far and which way the target is
// and, for a jump in the turn of a double play, which way they jump, from the side of the bag they are
// on (2 past it, 3 short of it) and the runner's slide.
void cThrowGoal::SetThrowValues(cPlayer* player, cChooseTarget* target, int planned)
{
    if (!mHasDestination)
        return;
    COORD3 position;
    float speed = 0.0f;
    GetStart(player, target, &position, 0, &speed, 0, 0, 0);
    COORD3 destination;
    if (mReceiver)
        destination = mReceiver->mPosition;
    else
        destination = GetDestination();
    float distance = Length(Subtract(destination, position));
    float throwHeading = GetThrowHeading(player, GetDestination(), target, planned);
    float direction = HeadingTo(position, GetDestination());
    if (mAnimation == ANIM_THROW_PIVOT_JUMP) {
        if (!mRunner) {
            player->mChooserValues.SetInUse(kValue49, 0);
        } else {
            int move = mRunner->mInt5B4;
            int side = player->GetPivotSide();
            switch (move) {
            case 12:
            case 14:
                if (side == 3)
                    player->mChooserValues.SetInUse(kValue49, 1);
                else
                    player->mChooserValues.SetInUse(kValue49, 0);
                break;
            case 13:
            case 15:
                if (side == 2)
                    player->mChooserValues.SetInUse(kValue49, 0);
                else
                    player->mChooserValues.SetInUse(kValue49, 1);
                break;
            case 11:
            case 16:
                if (side == 3)
                    player->mChooserValues.SetInUse(kValue49, 1);
                else if (side == 2)
                    player->mChooserValues.SetInUse(kValue49, 0);
                else
                    player->mChooserValues.SetInUse(kValue49, 2);
                break;
            default:
                player->mChooserValues.SetInUse(kValue49, 0);
                break;
            }
        }
    }
    player->mChooserValues.SetValue(kValue04, throwHeading);
    player->mChooserValues.SetValue(kValueDiveDirection, direction);
    player->mChooserValues.SetValue(kValue05, distance);
    player->mChooserValues.SetValue(kValue23, speed);
    // Set twice in EA's code too.
    player->mChooserValues.SetValue(kValue23, speed);
}

// Whether another throw is the same as this one, already under way: to the same player, or to within
// 15 feet of the same point. A throw over a runner may have turned into the one where they take the
// thrower down. The test of throw 29 stands here twice, as in EA's code.
bool cThrowGoal::HasSameGoal(const cThrowGoal* other)
{
    bool same = false;
    if (other && !(mAnimation == 29 && other->mAnimation != 29)) {
        if ((mAnimation == ANIM_THROW_TAKEN_DOWN && other->mAnimation != ANIM_THROW_JUMP
             && other->mAnimation != ANIM_THROW_PIVOT_JUMP && other->mAnimation != 26)
            || (mAnimation == 29 && other->mAnimation != 29) || other->mPlaysOnlyAnimation == 1
            || mPlaysOnlyAnimation == 1) {
            same = false;
        } else {
            cPlayer* receiver = mReceiver;
            cPlayer* otherReceiver = other->mReceiver;
            if (receiver && otherReceiver) {
                same = receiver == otherReceiver;
            } else {
                float distance = FlatDistanceSquared(GetDestination(), other->GetDestination());
                same = distance < 180.0f * 180.0f;
            }
        }
    }
    return same;
}
