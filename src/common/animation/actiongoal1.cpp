// The pitcher's windup (action kind 1) and the action that does nothing (kind 8).
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

// Plays the windup and goes on to the pitch from it: at once when the goal asks for one of the two
// deliveries, else once the player is in the wait that follows. With an action of kind 4 next, the
// wait has to be 98% through.
int cDeliveryGoal::Update(cPlayer* player)
{
    cAnimationNode* node = player->mNodes618[0];
    player->LookAt((cSceneObject*)0, 0.1f, 0, 0);
    if (mDelivery == 3) {
        node->SetState(0xA1183B01, false, 0);
        return player == player->mScene->mBall->mAttachedPlayer;
    }
    unsigned int kind = node->mKindId;
    if (kind == 0xA1183B01) {
        if (mDelivery == 1 || mDelivery == 2) {
            if (mDelivery == 1)
                player->mChooserValues.Set(kValue31, 0.0f);
            else
                player->mChooserValues.Set(kValue31, 1.0f);
            node->SetState(0x225A007B, false, 0);
            return 0;
        }
        node->SetState(0xCE8E4E29, false, 0);
    } else if (kind != 0xCE8E4E29 && kind != 0x225A007B) {
        node->SetState(0xA1183B01, false, 0);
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
int cDeliveryGoal::GetReleaseTime(float* time)
{
    *time = 0.0f;
    cAnimationState state;
    state.mFlags = 0;
    if (!GetMovementRequestOwner(this) || !GetMovementRequestOwner(this)->mNodes618[0])
        return 0;
    int result = GetMovementRequestOwner(this)->mNodes618[0]->PlayAhead(&state, 0xA1183B01,
                                                                        0x2F71A764, time, 0);
    return !(result & cAnimationNode::kReached);
}

// Nothing to clear.
void cPreviewGoal::Reset()
{
}

// Done as soon as it starts.
int cPreviewGoal::Update(cPlayer*)
{
    return 0;
}

// Takes the animation preview that starts the goal and does nothing with it.
void cPreviewGoal::SetPreview(const void*)
{
}
