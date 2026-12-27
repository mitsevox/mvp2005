#include "common/script/playanimation.h"

#include "common/ai/player/player.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"

// Leaves the animation unspecified until the script supplies a key.
cPlayAnimation::cPlayAnimation() : cScriptCommand(TYPE_ID), mAnimationState(0)
{
}

// Registers the named animation state to play.
void cPlayAnimation::Register()
{
    AddHash("AnimationState", &mAnimationState, "cState");
    AddString("ScriptInfo", 0, 0, "AnimationState");
}

// Makes the player on this track play the named animation.
void cPlayAnimation::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    if (mAnimationState) {
        cPlayer* player = context->GetTrackPlayer(track);
        if (player) {
            cPlayerAction* action = player->TakePooledActions(1);
            action->StartAnimation(mAnimationState);
            SubmitScriptAction(player, action);
        }
    }
}

// Creates an animation command on the main heap.
cTunables* cPlayAnimation::Create()
{
    return new (cMemHeap::sMain) cPlayAnimation;
}
