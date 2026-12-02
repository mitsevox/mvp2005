// Reach selection uses the movement goal initialized by action kind 10. Retail names this file
// through the path referenced at 0x8028D174. Its extent inside animation_all is provisional.
// The random call's __LINE__ value is EA's, set with #line.
#include "common/animation/movegoal.h"
#include "common/animation/chooser.h"
#include "common/ai/physics/ball.h"

extern "C" bool fn_8026DC5C(cPlayer* player, cChooseTarget* target);
extern "C" cScene* fn_8027A918(cMoveGoal* goal);
extern "C" unsigned int lbl_806242B4;

// Evaluates the holder-dependent reach option once for this goal.
void cMoveGoal::RollReach(cPlayer*, cScene* scene) {
    if ((mFlags & 0x00010000) == 0) {
        cChooseContext* holder = scene->mBall->mAttachedPlayer;
        if (holder) {
            float threshold = 0.8f + holder->GetPlayer()->mFloat68 * 0.18f;
            cRandomGenerator* random = fn_8027A918(this)->mRandom;
            float range = 1.0f;
#line 1361 "C:/mvp2004/source/common/animation/goals/reachgoal.cpp"
            unsigned int draw = random->Random(1000000, __FILE__, __LINE__);
            if ((float)draw * range * 0.000001f > threshold) {
                mFlags |= 0x00020000;
            }
        }
        mFlags |= 0x00010000;
    }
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
    return fn_8026DC5C(player, 0);
}
