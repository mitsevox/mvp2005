// The pitcher's windup (action kind 1) and the action that does nothing (kind 8).
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

// Plays the windup and goes on to the pitch from it: at once when the goal asks for one of the two
// deliveries, else once the player is in the wait that follows. With an action of kind 4 next, the
// wait has to be 98% through.
int cActionGoal1::Update(cPlayer* player)
{
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    player->LookAt((cSceneObject*)0, 0.1f, 0, 0);
    if (mUnk48 == 3) {
        fn_80381E9C(node, 0xA1183B01, 0, 0);
        return player == player->mScene->mBall->mAttachedPlayer;
    }
    unsigned int kind = node->mKindId;
    if (kind == 0xA1183B01) {
        if (mUnk48 == 1 || mUnk48 == 2) {
            if (mUnk48 == 1)
                player->mRecord734.Set(kValue31, 0.0f);
            else
                player->mRecord734.Set(kValue31, 1.0f);
            fn_80381E9C(node, 0x225A007B, 0, 0);
            return 0;
        }
        fn_80381E9C(node, 0xCE8E4E29, 0, 0);
    } else if (kind != 0xCE8E4E29 && kind != 0x225A007B) {
        fn_80381E9C(node, 0xA1183B01, 0, 0);
    }
    if (kind == 0xCE8E4E29) {
        if (GetNextAction()->mKind == 4) {
            float played = node->GetAnimationTime(0);
            if (played < 0.0f || played > 0.98f)
                return 0;
        } else {
            return 0;
        }
    }
    return 1;
}

// Reads how long the windup takes to let go of the ball. Returns whether it is known.
int cActionGoal1::GetReleaseTime(float* time)
{
    *time = 0.0f;
    cAnimationState state;
    state.mFlags = 0;
    if (!GetMovementRequestOwner(this) || !GetMovementRequestOwner(this)->mNodes618[0])
        return 0;
    int result = fn_80386110((cPlayerNode618*)GetMovementRequestOwner(this)->mNodes618[0], &state,
                             0xA1183B01, 0x2F71A764, time, 0);
    return !(result & 0x10000);
}

// Nothing to clear.
void cActionGoal8::Reset()
{
}

// Done as soon as it starts.
int cActionGoal8::Update(cPlayer*)
{
    return 0;
}
