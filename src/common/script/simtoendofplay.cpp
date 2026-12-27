#include "common/script/simtoendofplay.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/gamelib.h"

// Initializes the end-of-play command's tuning record.
cSimToEndOfPlay::cSimToEndOfPlay() : cScriptCommand(gSimToEndOfPlayType)
{
}

// Requests end-of-play simulation through the scene's current state.
void cSimToEndOfPlay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mScene->SimulateToEndOfPlay();
}

// Holds the script until the scene clears the simulation flag.
int cSimToEndOfPlay::Update(cScriptCommandContext* context, int, float, float, float)
{
    return !context->mScene->mSimulateToEndOfPlay;
}

// Allocates an end-of-play command on the main heap.
cTunables* cSimToEndOfPlay::Create()
{
    return new (cMemHeap::sMain) cSimToEndOfPlay;
}
