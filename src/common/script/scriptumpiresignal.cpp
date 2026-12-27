#include "common/script/scriptumpiresignal.h"

#include "common/ai/player/player.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"

// Leaves the umpire signal unspecified until the script selects one.
cScriptUmpireSignal::cScriptUmpireSignal() : cScriptCommand(TYPE_ID), mUmpireSignal(0)
{
}

// Exposes the existing umpire signal choices by name.
void cScriptUmpireSignal::Register()
{
    AddEnum("UmpireSignal", &mUmpireSignal, gUmpireSignalNames);
}

// Has the umpire on this track turn to home plate and give the selected signal.
void cScriptUmpireSignal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    if (mUmpireSignal) {
        cPlayer* umpire = context->GetTrackPlayer(track);
        if (umpire)
            SubmitScriptAction(
                umpire, CreateUmpireSignal(umpire, mUmpireSignal, GetBasePosition(BASE_HOME)));
    }
}

// Creates an umpire command on the main heap.
cTunables* cScriptUmpireSignal::Create()
{
    return new (cMemHeap::sMain) cScriptUmpireSignal;
}
