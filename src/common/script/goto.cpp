#include "common/script/goto.h"

#include "common/ai/player/player.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"
#include "gamelib/gamelib.h"

// Starts with no destination script set.
cGoto::cGoto() : cScriptCommand(0x0F275081)
{
    mScript = 0;
}

// Registers the destination script and shows its name in the script summary.
void cGoto::Register()
{
    AddHash("Script", &mScript, "cScript");
    AddString("ScriptInfo", 0, 0, "Script");
}

// Queues the configured script as the next destination.
void cGoto::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mPendingGoto = mScript;
}

// Holds before advancing while the direct transfer is pending.
int cGoto::Update(cScriptCommandContext*, int, float, float, float)
{
    return 0;
}

// Allocates a new transfer command on the game heap.
cTunables* cGoto::Create()
{
    return new (cMemHeap::sMain) cGoto;
}
