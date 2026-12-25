// The kinds of transition between two pictures.
const char* gTransitionNames =
    "CrossFade,ttFadeToWhite,ttFadeToBlack,ttFadeFromWhite,ttFadeFromBlack,"
    "ttFadeToWhiteThenFadeBack,ttFadeToBlackThenFadeBack,";

#include "common/script/transitionwipe.h"

#include "common/render/native_render_api.h"
#include "common/render/screeneffects.h"
#include "common/script/scriptcommandcontext.h"

// Starts at the first wipe type. Registration supplies the duration default.
cTransitionWipe::cTransitionWipe() : cScriptCommand(HashString("cTransitionWipe", 0)), mTransitionType(0)
{
}

// Registers the wipe style and duration in seconds.
void cTransitionWipe::Register()
{
    AddEnum("TransitionType", &mTransitionType, gTransitionNames, 0);
    AddFloat("Duration", &mDuration, 0, "0.5");
}

// Starts the requested wipe with its duration in frames.
void cTransitionWipe::Begin(cScriptCommandContext*, int, float, float, float)
{
    cPresentationTransition* transition = cPresentationTransition::Get();
    transition->Start(mTransitionType + 1, (int)(mDuration * 60.0f), 0);
}

// Creates a wipe command on the game heap.
cTunables* cTransitionWipe::Create()
{
    return new (gMainHeap) cTransitionWipe;
}
