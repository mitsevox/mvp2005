#include "common/script/gosub.h"

#include "common/ai/player/player.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"
#include "gamelib/gamelib.h"

// Starts with no subroutine queued by this command.
cGosub::cGosub() : cScriptCommand(0xF4115D88)
{
    mScript = 0;
}

// Registers the subroutine to call and shows its name in the script summary.
void cGosub::Register()
{
    AddHash("Script", &mScript, "cScript");
    AddString("ScriptInfo", 0, 0, "Script");
}

// Queues the configured subroutine for the executor.
void cGosub::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mPendingGosub = mScript;
}

// Advances the caller's track step before control transfers.
int cGosub::Update(cScriptCommandContext* context, int track, float, float, float)
{
    context->AdvanceTrackStep(track);
    return 0;
}

// Allocates a new subroutine command on the game heap.
cTunables* cGosub::Create()
{
    return new (cMemHeap::sMain) cGosub;
}
