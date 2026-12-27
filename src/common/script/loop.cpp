#include "common/script/loop.h"

#include "common/script/scriptcommandcontext.h"
#include "gamelib/gamelib.h"

// Registers the loop command's tuning kind.
cLoop::cLoop() : cScriptCommand(0x0F2A0DC2)
{
}

// A loop has no per-command settings.
void cLoop::Register()
{
}

// Clears the active step's counters and timing to restart it.
void cLoop::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    context->RestartTrackStep(track);
}

// Allocates a new loop command on the game heap.
cTunables* cLoop::Create()
{
    return new (cMemHeap::sMain) cLoop;
}
