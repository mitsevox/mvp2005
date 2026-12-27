#include "common/script/waitforactiveactors.h"

#include "common/ai/player/player.h"
#include "common/script/scriptcommandcontext.h"

// Waits on the active actor set until the script requests one actor.
cWaitForActiveActors::cWaitForActiveActors()
    : cScriptCommand(TYPE_ID), mWaitForSpecificActor(false), mWaitActor(0)
{
}

// Registers the optional actor that must finish before the script continues.
void cWaitForActiveActors::Register()
{
    AddBool("WaitForSpecificActor", &mWaitForSpecificActor, "", "0");
    AddEnum("WaitActor", &mWaitActor, gActorNames);
}

// The actor selection requires no sanitizing after its settings are loaded.
void cWaitForActiveActors::OnLoaded(unsigned int nameHash)
{
}

// Holds the script until every actor, or the one the script names, has run out of commands and
// finished its last animation.
int cWaitForActiveActors::Update(cScriptCommandContext* context, int, float, float, float)
{
    if (!mWaitForSpecificActor) {
        for (int i = 0; i < 13; ++i) {
            int track = i + 2;
            if (context->IsTrackActive(track))
                return 0;
            cPlayer* player = context->GetTrackPlayer(track);
            if (player && (player->mActions
                    || player->mNodes618[0]->GetAnimationTime(0) < 1.0f))
                return 0;
        }
        return 1;
    }
    for (int i = 0; i < 13; ++i) {
        int track = i + 2;
        if (context->GetTrackActorSelector(track) == mWaitActor) {
            if (!context->IsTrackActive(track)) {
                cPlayer* player = context->GetTrackPlayer(track);
                if (player && !player->mActions && player->mNodes618[0]->GetAnimationTime(0) >= 1.0f)
                    return 1;
            }
            break;
        }
    }
    return 0;
}

// Creates an actor wait command on the main heap.
cTunables* cWaitForActiveActors::Create()
{
    return new (cMemHeap::sMain) cWaitForActiveActors;
}
