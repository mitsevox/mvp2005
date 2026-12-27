#include "common/script/homeruncelebration.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/general/stadium.h"
#include "common/script/scriptcommandcontext.h"

// Registers the home run celebration command with the script tuning system.
cHomerunCelebration::cHomerunCelebration() : cScriptCommand(0xECDFF60E)
{
}

// The celebration command has no tunable fields.
void cHomerunCelebration::Register()
{
}

// There is no command state to reset.
void cHomerunCelebration::OnLoaded(unsigned int nameHash)
{
}

// Cues the stadium scoreboard to start its celebration display.
void cHomerunCelebration::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mScene->mScoreboard->StartCelebration();
}

// Allocates a new celebration command from the game heap.
cTunables* cHomerunCelebration::Create()
{
    return new (cMemHeap::sMain) cHomerunCelebration;
}
