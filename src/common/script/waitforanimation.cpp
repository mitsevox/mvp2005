#include "common/script/waitforanimation.h"

#include "common/ai/player/player.h"
#include "common/animation/movementgoal.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/gamelib.h"

// Registers the animation wait's tuning kind.
cWaitForAnimation::cWaitForAnimation() : cScriptCommand(0x3C5D0164)
{
}

// The command uses the track's current actor with no settings of its own.
void cWaitForAnimation::Register()
{
}

// Holds this track while its actor has an outstanding action that cannot be skipped.
int cWaitForAnimation::Update(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        cPlayerAction* action = player->mActions;
        if (action && (CountLinkedActions(action) != 1 || !action->IsFinished(player, 0)))
            return 0;
    }
    return 1;
}

// Allocates a new animation wait on the game heap.
cTunables* cWaitForAnimation::Create()
{
    return new (cMemHeap::sMain) cWaitForAnimation;
}
