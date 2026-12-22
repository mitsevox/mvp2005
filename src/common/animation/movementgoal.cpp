// Movement goals share the layout set by the retail action initializer at 0x8027A84C.
// The grouping and original file edges in animation_all are provisional.
#include "common/animation/movementgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"

extern "C" bool fn_80381E9C(cPlayerNode618*, unsigned int, bool, unsigned int);

extern "C" cPlayer* GetMovementRequestOwner(const cMovementRequest* request);
extern "C" int fn_80299100(cActionGoal13* goal, cPlayer* player, cPlayer* otherPlayer);
extern "C" bool fn_8028F610(cGoalMovement* request, cPlayer* player);
extern "C" void fn_802977FC(cGoalMovement* request, cPlayer* player, cChooseTarget* target,
                            int event, float time, COORD3* points, int* selection, int pointCount);
extern "C" bool fn_802987C8(cGoalMovement* request, cGoalMovement* other, cPlayer* player, cChooseTarget* target);

// Clears the base target and options when an action starts using movement kind 4.
void cMovementGoal4::Reset() {
    mEvent = 2;
    mBase = -1;
    mFlag13 = mHasUnk54 = mUseUnk4C = 0;
    mUnk5C = -1.0f;
}

// Sets the movement point on the field plane in both requests.
cMovementGoal4* cMovementGoal4::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    mMovement->SetDestination(destination);
    return this;
}

// Targets a named base and updates the inner movement request.
cMovementGoal4* cMovementGoal4::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
    mMovement->SetBase(base);
    return this;
}

// Sends the player to a side's dugout, or to a point when one is given.
cMovementGoal4* cMovementGoal4::SetDugoutDestination(int side, const COORD3* point) {
    if (point) {
        SetDestination(*point);
    } else {
        COORD3 dugout = fn_801837F4(GetMovementRequestOwner(this)->mScene->mStadium, side);
        SetDestination(dugout);
    }
    return this;
}

// Enables the same movement option on the action payload and its inner goal.
cMovementGoal4* cMovementGoal4::EnableFlag13() {
    mFlag13 = 1;
    mMovement->SetFlag13(mFlag13);
    return this;
}

// Supplies the same direction projected onto the field plane to both requests.
cMovementGoal4* cMovementGoal4::SetDirection(COORD3 direction) {
    direction.y = 0.0f;
    cMovementRequest::SetDirection(direction);
    mMovement->SetDirection(direction);
    return this;
}

// Carries a positive motion override and the owning player's reference value into movement selection.
cMovementGoal4* cMovementGoal4::SetUnk4C(float value) {
    if (value > 0.0f) {
        mUnk4C = value;
        mUseUnk4C = 1;
    } else {
        mUseUnk4C = 0;
    }
    mMovement->SetUnk74(value);
    mMovement->SetUnk78(GetMovementRequestOwner(this)->mFloat724);
    return this;
}

// Marks the payload's extra motion value as present and forwards it to the inner goal.
cMovementGoal4* cMovementGoal4::SetUnk54(float value) {
    mHasUnk54 = 1;
    mUnk54 = value;
    mMovement->SetUnk80(value);
    return this;
}

// Updates the motion value used to compare movement requests.
cMovementGoal4* cMovementGoal4::SetUnk5C(float value) {
    mUnk5C = value;
    mMovement->SetUnk84(value);
    return this;
}

// Asks whether the prepared movement can be used for this player.
bool cMovementGoal4::IsEligible(cPlayer* player) {
    return fn_8028F610(mMovement, player);
}

// Tests the animation node selected by the inner movement request.
bool cMovementGoal4::HasUnkNodeKind() {
    return mMovement->HasUnkNodeKind();
}

// Supplies the action's setup to the inner request and keeps the resulting selection state.
int cMovementGoal4::Update(cPlayer* player) {
    PassUnk38(mUnk38);
    PassUnk34(mUnk34);
    PassUnk40(mUnk40);
    if ((unsigned int)player->mSlot < 9) {
        WatchBall(player->mScene, player, 0);
    }
    mMovement->Update(player);
    mUnk0C = mMovement->mUnk0C;
}

// Selects a movement for the animation target unless the owning action skips selection.
void cMovementGoal4::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                    COORD3* points, int* selection, int pointCount) {
    if (mAction->mSkip) {
        target->mUnkD8 = 1;
    } else {
        if (event == 1) {
            event = mEvent;
        }
        PassUnk38(mUnk38);
        PassUnk34(mUnk34);
        PassUnk40(mUnk40);
        fn_802977FC(mMovement, player, target, event, time, points, selection, pointCount);
    }
}

// Compares what the two actions request from the inner movement goal.
bool cMovementGoal4::HasSameMovement(const cMovementGoal4& other, cPlayer* player, cChooseTarget* target) {
    return fn_802987C8(mMovement, other.mMovement, player, target);
}

// Initializes the inner movement selection and its optional values for a new animation action.
void cGoalMovement::Reset() {
    mFlag13 = mUseUnk7C = mUnkFlags15 = mUseUnk80 = mUseUnk74 = 0;
    mEvent = 2;
    mUnk4C = 0;
    mUnk50 = -1;
    mBase = -1;
    mUnkMode = -1;
    mUnk158 = 0.0f;
    mUnk15C = 0.0f;
    mUnk88 = 0.0f;
    mUnk70 = -1.0f;
    mUnk84 = -1.0f;
    mUnk78 = -1.0f;
    mUnk7C = -1.0f;
    mUnk184 = 0.0f;
    mUnk188 = 1.0f;
    mAlternateMovement = mSuppressAlternateMovement = 0;
    mUnk54 = 0;
    mUnk58 = 0;
    mUnk160 = 0;
    mUnk164 = gZeroCoord3;
    mUnk170 = gZeroCoord3;
    mUnk17C = 5;
    mUnk180 = 2;
    mHasAlternateDirection = mUnkFlag11 = 0;
    mUnk98 = 0;
    mFlag12 = 0;
}

// Clears the selected movement before evaluating a new request.
void cGoalMovement::ClearResult() {
    mUnk0C = 0;
    mUnk4C = 0;
    mUnk50 = 0;
    mUnk54 = 0;
    mUnk58 = 0;
}

// Supplies a destination projected onto the field plane.
cGoalMovement* cGoalMovement::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    return this;
}

// Sets the inner goal's destination to the supplied base.
cGoalMovement* cGoalMovement::SetBase(int base) {
    mBase = base;
    COORD3 destination = GetMovementBasePoint(this, base);
    SetDestination(destination);
    return this;
}

// Supplies a direction along the field plane to the animation request.
cGoalMovement* cGoalMovement::SetDirection(COORD3 direction) {
    direction.y = 0.0f;
    cMovementRequest::SetDirection(direction);
    return this;
}

// Enables a positive motion override. A nonpositive value restores ordinary selection.
cGoalMovement* cGoalMovement::SetUnk74(float value) {
    if (value > 0.0f) {
        mUnk74 = value;
        mUseUnk74 = 1;
    } else {
        mUseUnk74 = 0;
    }
    return this;
}

// Enables the override supplied by the action's extra motion value.
cGoalMovement* cGoalMovement::SetUnk80(float value) {
    mUnk80 = value;
    mUseUnk80 = 1;
    return this;
}

// Stores the motion value later used when comparing movement requests.
cGoalMovement* cGoalMovement::SetUnk84(float value) {
    mUnk84 = value;
    return this;
}

// Checks the owning player's animation node against the kind required by this movement test.
bool cGoalMovement::HasUnkNodeKind() {
    cPlayer* player = GetMovementRequestOwner(this);
    if (player) {
        cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
        if (node && node->mKindId == 0x998C3D11) {
            return true;
        }
    }
    return false;
}

// Evaluates the inner movement request against the current player.
int cGoalMovement::Update(cPlayer* player) {
    return SelectMovementForPlayer(player);
}

// Keeps a fallback animation for active transition codes, or tries a new movement selection.
int cGoalMovement::SelectMovementForCurrentAnimation(cPlayer* player) {
    if (!IsAnimationCode28Or29(player, 0) && !IsAnimationCode30(player, 0) &&
        !IsAnimationCode20To27(player, 0)) {
        if (SelectSpecialMovement(player))
            return 2;
    } else {
        SetFallbackMovementAnimation(player);
    }
    return 1;
}

// Runs the movement evaluation used when the selected request mode is 64.
int cGoalMovement::UpdateMode64(cPlayer* player) {
    return EvaluateMode64(player);
}

// Uses the requested run-speed scale when present, otherwise calculates the movement speed.
float cGoalMovement::GetMovementSpeed(cPlayer* player, cChooseTarget* target) {
    float speed = -1.0f;
    if (mUseUnk80)
        speed = player->GetScaledRunSpeed(mUnk80);
    else
        speed = CalculateMovementSpeed(player, target, -1, 0);
    return speed;
}

// Chooses a fallback animation from the player's slot and recorded base.
void cGoalMovement::SetFallbackMovementAnimation(cPlayer* player) {
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    if (player->mSlot == 9) {
        if (player->cPlayerPart58C::mInt30 == -1)
            fn_80381E9C(node, 0x94C34DBD, false, 0);
        else
            fn_80381E9C(node, 0x0E42832C, false, 0);
    } else {
        fn_80381E9C(node, 0xEA68D008, false, 0);
    }
}

// Lists the animation ids for a movement mode in the order used by the chooser.
int cGoalMovement::GetCandidateAnimationIds(int mode, unsigned int* animationIds) {
    int count = 0;
    switch (mode) {
    case 1:
        AddCandidateAnimationId(animationIds, 0xEA68D008, &count);
        AddCandidateAnimationId(animationIds, 0x0E42832C, &count);
        break;
    case 2:
        AddCandidateAnimationId(animationIds, 0x58A2B20F, &count);
        break;
    case 4:
        AddCandidateAnimationId(animationIds, 0x12A7B064, &count);
        break;
    case 8:
        AddCandidateAnimationId(animationIds, 0x67A49CBA, &count);
        break;
    case 16:
    case 32:
        AddCandidateAnimationId(animationIds, 0x2D9F492A, &count);
        break;
    case 64:
        break;
    }
    return count;
}

// Keeps the candidate count in step with the animation ids written for the chooser.
void cGoalMovement::AddCandidateAnimationId(unsigned int* animationIds, unsigned int animationId, int* count) {
    animationIds[(*count)++] = animationId;
}

// Reads the selected destination, including the alternate target when active.
COORD3 cGoalMovement::GetMovementDestination() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk164;
    }
    return mDestination;
}

// Distinguishes a direction supplied with the request from the alternate direction choice.
int cGoalMovement::HasMovementDirection() {
    if (mUnk4C == 2 || mUnk4C == 4)
        return mHasDirection;
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mHasAlternateDirection;
    }
    return mHasDirection;
}

// Uses the requested direction for modes 2 and 4, even when the alternate target is active.
COORD3 cGoalMovement::GetMovementDirection() {
    if (mUnk4C == 2 || mUnk4C == 4)
        return mDirection;
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk170;
    }
    return mDirection;
}

// Supplies the allowance used to choose movement for the active target.
int cGoalMovement::GetMovementAllowance() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk17C;
    }
    return mUnk40;
}

// Supplies the setup choice used for the active target.
int cGoalMovement::GetMovementSetup() {
    if (mAlternateMovement) {
        if (!mSuppressAlternateMovement)
            return mUnk180;
    }
    return mUnk38;
}

// Clears a pending alternate move so the request can be evaluated again.
int cGoalMovement::ClearAlternateMovement() {
    if (mAlternateMovement) {
        mAlternateMovement = 0;
        mUnk0C = 0;
        mUnk4C = 0;
        mUnk158 = 0.0f;
        ++mUnk160;
        return 1;
    }
    return 0;
}

// Uses selection status 2 when there is no pending alternate move to clear.
int cGoalMovement::ClearAlternateMovementForSelection() {
    if (mAlternateMovement) {
        mAlternateMovement = 0;
        mUnk0C = 0;
        mUnk4C = 0;
        mUnk158 = 0.0f;
        ++mUnk160;
        return 1;
    }
    return 2;
}

// Starts the kind-0 payload with no selection or animation stage carried over.
void cActionGoal0::Reset() {
    mEvent = 9;
    mUnk48 = 0;
    mUnk4C = 0;
}

// Swings the bat (0), or checks the swing: 1 plays the check over the swing first, 2 goes straight
// to bringing the bat back.
int cActionGoal0::Update(cPlayer* player) {
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    switch (mUnk48) {
    case -1:
        break;
    case 0:
        fn_80381E9C(node, 0x53CFCF84, 0, 0);
        if (node->mKindId == 0x53CFCF84)
            return 0;
        break;
    case 1:
        fn_80381E9C(node, 0x294A8535, 0, 0);
        if (node->mUnk83C == 0x294A8535)
            break;
        // Falls through: once the check has played, the bat comes back.
    case 2:
        switch (mUnk4C) {
        case 0:
            fn_80381E9C(node, 0x18AC23C2, 0, 0);
            if (node->mUnk83C == 0x18AC23C2) {
                mUnk4C = 1;
                return 1;
            }
            break;
        case 1:
            if (node->mKindId == 0x18AC23C2) {
                mUnk4C = 2;
                return 0;
            }
            break;
        }
        break;
    }
    return 1;
}

// Plans the swing up to an event, with the player where they are.
void cActionGoal0::SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                                  COORD3* points, int* selection, int pointCount) {
    if (event == 1)
        event = mEvent;
    int blended = 0;
    unsigned int key = GetEventKey(event, &blended);
    int flags = 0;
    if (blended)
        flags = 4;
    if (mUnk48 == 0)
        target->SetKind(0x53CFCF84);
    float left = 0.0f;
    fn_80386110((cPlayerNode618*)player->mNodes618[0], target, 0x53CFCF84, key, &left, flags | 2);
    target->mUnkD8 = 1;
    target->AddPlanTime(left);
    FillPoints(target, pointCount, selection, points);
}

// The animation event behind an event number, as this goal plays it, and whether it is to be
// looked for with the animations blended.
unsigned int cActionGoal0::GetEventKey(int event, int* blended) {
    unsigned int key = 0;
    *blended = 0;
    switch (event) {
    case 2:
        key = lbl_806242B4;
        break;
    case 8:
        key = 0x9DB287CD;
        break;
    case 9:
        key = 0xC45471DE;
        break;
    case 10:
        key = 0x9DB287CD;
        *blended = 1;
        break;
    case 11:
        key = 0xA47337B4;
        break;
    case 12:
        key = 0xA47337B4;
        *blended = 1;
        break;
    }
    return key;
}

// Clears the state inherited from a previous movement comparison.
void cActionGoal13::Reset() {
    mUnk48 = 0;
    mEvent = 2;
    mUnk60 = 0;
    mUnk64 = 0;
    mOtherPlayer = 0;
    mUnk50 = gZeroCoord3;
    mUnk68 = 0;
    mUnk6C = 0;
}

// Keeps an alternate player and saves its movement destination when available.
cActionGoal13* cActionGoal13::SetAlternatePlayer(cPlayer* player, int enabled) {
    mUnk48 = enabled;
    mOtherPlayer = player;
    cPlayerAction* action = player->mActions;
    if (action && action->GetGoal()->mHasDestination)
        mUnk50 = action->GetGoal()->GetDestination();
    return this;
}

// Sets the point on the ground to run to.
cActionGoal13* cActionGoal13::SetDestination(COORD3 destination) {
    destination.y = 0.0f;
    StoreDestination(destination);
    return this;
}

// Uses the shared direction setter for this action payload.
cActionGoal13* cActionGoal13::SetDirection(COORD3 direction) {
    cMovementRequest::SetDirection(direction);
    return this;
}

// Runs with the other player, eyes on them. Done when the other player is taken off the field.
int cActionGoal13::Update(cPlayer* player) {
    int result = 1;
    if (mOtherPlayer->mModelNoPose) {
        if (player->mWatchingBall) {
            player->LookAt((cSceneObject*)0, 0.2f, 0, 0);
            player->SetWatchingBall(0);
        }
        return 0;
    }
    if (mOtherPlayer) {
        player->SetWatchingBall(1);
        player->LookAt(mOtherPlayer, 0.2f, 0, 0);
    }
    cChooseCache& cache = gChooseCache;
    if (!cache.FindOwner(player)) {
        if (mUnk48 && !mUnk60) {
            result = UpdateWithAlternateMovement(player, mOtherPlayer);
        } else {
            result = fn_80299100(this, player, mOtherPlayer);
            mUnk60 = 0;
        }
    }
    return result;
}

// Runs the alternate update using the movements of both players.
int cActionGoal13::UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer) {
    return EvaluateAlternateMovement(player, otherPlayer);
}

// Supplies the default movement points and clears the skipped-selection flag.
void cActionGoal13::SelectMovement(cPlayer*, cChooseTarget* target, int, float, COORD3* points,
                                   int* selection, int pointCount) {
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 0;
}

// Compares alternate movement for the same player within the ground-plane tolerance.
bool cActionGoal13::HasSameAlternateMovement(const cActionGoal13* other) const {
    if (other && (other->mUnk48 == mUnk48 || mUnk64) &&
        other->mOtherPlayer && other->mOtherPlayer == mOtherPlayer) {
        return FlatLengthSquared(Subtract(mUnk50, other->GetAlternateDestination())) <= 14400.0f;
    }
    return false;
}

// Starts a kind-7 action without a movement choice.
void cActionGoal7::Reset() {
    mEvent = 0;
}

// Puts the player at the destination at once, facing the direction when there is one.
int cActionGoal7::Update(cPlayer* player) {
    if (mHasDestination) {
        if (mHasDirection) {
            float heading = GetHeading(mDirection);
            PlacePlayer(player, GetDestination(), &heading);
        } else {
            PlacePlayer(player, GetDestination(), 0);
        }
    }
    return 2;
}

// Plans the player standing at the destination, with no time gone by.
void cActionGoal7::SelectMovement(cPlayer* player, cChooseTarget* target, int, float,
                                  COORD3* points, int* selection, int pointCount) {
    target->mKindId = GetStandAnimation(player);
    target->mTime = 0.0f;
    target->mFlags = cAnimationState::kHasTime | cAnimationState::kHasKind;
    target->PlaceAt(GetDestination());
    if (mHasDirection) {
        float heading = GetHeading(mDirection);
        target->Face(heading);
    }
    target->SetSpeed(0.0f);
    target->AddPlanTime(0.0f);
    FillPoints(target, pointCount, selection, points);
    target->mUnkD8 = 1;
}

// Whether another goal of this kind puts the player within two feet of the same point.
bool cActionGoal7::HasSameGoal(const cActionGoal7& other) {
    return FlatLengthSquared(Subtract(other.GetDestination(), GetDestination())) < 576.0f;
}

// Stops everything the player is playing, moves them there and has them look straight ahead. In
// scene mode 7 the pitcher is put on the ground at that spot, so that they stand on the mound.
void PlacePlayer(cPlayer* player, const COORD3& position, const float* heading) {
    cPlayerNode618** nodes = (cPlayerNode618**)player->mNodes618;
    fn_80381E9C(nodes[2], 0, 0, 0);
    fn_80381E9C(nodes[1], 0, 0, 0);
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    node->Unk803814A4(0.0f, GetStandAnimation(player), 0);
    player->mRecord734.SetValue(kValue01, 0.0f);
    if (player->mSlot == kSlotPitcher && player->mScene->mMode == 7) {
        COORD3 ground = position;
        cStadium* stadium = player->mScene->mStadium;
        ground.y = stadium->GetHeight(position);
        player->SetPosition(ground);
        player->SetVec320(position);
    } else {
        player->SetPosition(position);
        player->SetVec320(position);
    }
    player->GetPose()->SetPosition(position);
    if (heading) {
        COORD3 angles = gZeroCoord3;
        angles.y = *heading;
        player->SetVec32C(angles);
        player->Unk80244858(*heading);
    }
    player->ClientSlot13();
    player->LookAt((cSceneObject*)0, 1.0f / 60.0f, 0, 0);
}

// The batter waits for a pitch, runners stand off their base, the pitcher holds the ball. Fielders
// share one animation.
unsigned int GetStandAnimation(cPlayer* player) {
    switch (player->mSlot) {
    case kSlotBatter:
        return 0x94C34DBD;
    case kSlotRunnerFirst:
    case kSlotRunnerSecond:
    case kSlotRunnerThird:
    case kSlotOnDeck:
        return 0x0E42832C;
    case kSlotPitcher:
        return 0xFFE46816;
    case kSlotDugout:
    case 17:
        return 0xB632DA95;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    default:
        return 0xEA68D008;
    }
}
