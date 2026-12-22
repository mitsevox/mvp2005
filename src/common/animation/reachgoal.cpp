// Reach selection uses the movement goal initialized by action kind 10. Retail names this file
// through the path referenced at 0x8028D174. Its extent inside animation_all is provisional.
// The random call's __LINE__ value is EA's, set with #line.
#include "common/animation/movegoal.h"
#include "common/animation/chooser.h"
#include "common/ai/physics/ball.h"

extern "C" cTPScene* GetMovementRequestScene(cMovementRequest* request);
extern "C" unsigned int lbl_806242B4;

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

// Prepares the reach mode and repeats selection if the resulting mode changed.
void cMoveGoal::ApplyReachMode(cPlayer* player, cChooseTarget* target) {
    if (mFlag15)
        mMode = ChooseReachModeFromFieldPosition(player);

    int mode = mMode;
    if ((unsigned int)mode <= 1) {
        if (mMovement->mUnk0C > 1 && mMovement->mUnk4C == 8)
            mode = 20;
        if (mFlag20)
            mode = 20;
    }

    mSelectedMode = mode;
    PrepareMovementSelection(player, target);
    mSelectedMode = AdjustReachMode(mode, player, target);
    if (mSelectedMode != mode)
        PrepareMovementSelection(player, target);
    player->SetMoveId(mSelectedMode);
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
    return Unk8026DC5C(player, 0);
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
