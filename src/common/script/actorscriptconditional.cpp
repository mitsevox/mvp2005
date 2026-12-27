#include "common/script/actorscriptconditional.h"

#include "common/animation/chooser.h"

// Starts with the odds check disabled and a zero chance.
cActorScriptConditional::cActorScriptConditional()
    : cScriptCommand(0x323DA6EA)
{
    mOnOdds = false;
    mOddsValue = 0.0f;
}

// Exposes the odds check and the actor commands it can start.
void cActorScriptConditional::Register()
{
    AddBool("OnOdds", &mOnOdds, 0, 0);
    AddFloat("OddsValue", &mOddsValue, "0,1,0.01", 0);
    AddParsable("linearscript", "funclist", &mSequence,
        "cTeleportActor,cPlayAnimation,cScriptRunGoal,cScriptIdleGoal,cScriptWaitGoal,cDebugPrint,"
        "cActorScriptConditional,cLoop,cWaitForAnimation,cScriptReachGoal,cPlayerAttributes,"
        "cScriptUmpireSignal,cPause");
    AddString("ScriptInfo", 0, 0, "OddsValue");
}

// Starts the nested sequence on this track when the actor's odds check passes.
void cActorScriptConditional::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    if (mOnOdds) {
        if (context->mScene->RandomFloat(1.0f,
                "/mvp2004/source/common/script/actorscriptconditional.cpp", 54) < mOddsValue)
            context->StartTrackSequence(track, &mSequence);
    }
}

// Allocates an actor condition on the game heap.
cTunables* cActorScriptConditional::Create()
{
    return new (cMemHeap::sMain) cActorScriptConditional;
}
