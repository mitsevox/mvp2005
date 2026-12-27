#include "common/script/scriptstopsavingreplay.h"

#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"

// Registers the stop-saving command with the script tuning system.
cScriptStopSavingReplay::cScriptStopSavingReplay() : cScriptCommand(0xF5F663D8)
{
}

// Keeps what has been recorded so far: from here on a second, short recording runs beside it.
void cScriptStopSavingReplay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mScene->mSamples.ActivateSecondaryBuffer();
}

// Allocates a new stop-saving command from the game heap.
cTunables* cScriptStopSavingReplay::Create()
{
    return new (cMemHeap::sMain) cScriptStopSavingReplay;
}
