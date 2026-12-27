#include "common/script/assignondeckbatter.h"

#include "common/ai/bench/benchai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"

// Registers the on-deck assignment with the tuning system.
cAssignOnDeckBatter::cAssignOnDeckBatter() : cScriptCommand(TYPE_ID)
{
}

// Sends the next batter in the line-up to the on-deck circle.
void cAssignOnDeckBatter::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cTPScene* scene = context->mScene;
    cInGameState* game = scene->mBackend->mGame.mState;
    int side = game->GetBattingSide();
    cInGameTeam* team = &game->mTeams[side];
    cPlayer* batter = scene->GetPlayerByID(side, team->GetBatter(team->GetUpcomingBatter(1)));
    context->mScene->mUnk700->mBenchAI->AssignOnDeckBatter(batter);
}

// Creates an on-deck assignment on the main heap.
cTunables* cAssignOnDeckBatter::Create()
{
    return new (cMemHeap::sMain) cAssignOnDeckBatter;
}
