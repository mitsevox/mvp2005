#include "scriptconditions.h"
#include "common/animation/chooser.h"

extern unsigned int lbl_8068B7D4;

// Starts with the odds check disabled and a zero chance.
cActorScriptConditional::cActorScriptConditional()
    : cScriptCommand(0x323DA6EA)
{
    mOnOdds = false;
    mOddsValue = 0.0f;
}

// Releases the nested sequence when the actor command is discarded.
cActorScriptConditional::~cActorScriptConditional()
{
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

// Supplies the actor condition's tuning name.
const char* cActorScriptConditional::GetName()
{
    return "cActorScriptConditional";
}

// Identifies actor conditions in the tuning registry.
unsigned int cActorScriptConditional::GetTypeId()
{
    return 0x323DA6EA;
}

// Allocates an actor condition on the game heap.
cTunables* cActorScriptConditional::Create()
{
    return new (gMainHeap) cActorScriptConditional;
}

// Starts the nested sequence on this track when the actor's odds check passes.
void cActorScriptConditional::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    if (mOnOdds) {
        float range = 1.0f;
        if (!(context->mScene->mRandom->Random(1000000,
                "/mvp2004/source/common/script/actorscriptconditional.cpp", 54) * range * 0.000001f >= mOddsValue))
            context->StartTrackSequence(track, &mSequence);
    }
}

// Starts with the general condition's checks disabled.
cGeneralScriptConditional::cGeneralScriptConditional()
    : cScriptCommand(0x377EB5AF)
{
    mOnOdds = false;
    mOddsValue = 0.0f;
    mOnHandedness = false;
    mHand = 0;
    mHandActor = 0;
    mOnPos = false;
    mOnHitDest = false;
    mPos = 0;
    mPosActor = 0;
    mOnStarLevel = false;
    mStarLevelActor = 0;
    mIsStar = false;
    mOnStarHead = false;
    mStarHeadActor = 0;
    mIsStarHead = false;
    mOnDugout = false;
    mIsHomeDugout = false;
    mOnOffensiveController = false;
    mIsHuman = false;
}

// Releases the nested sequence when the general condition is discarded.
cGeneralScriptConditional::~cGeneralScriptConditional()
{
}

// Supplies the general condition's tuning name.
const char* cGeneralScriptConditional::GetName()
{
    return "cGeneralScriptConditional";
}

// Identifies general conditions in the tuning registry.
unsigned int cGeneralScriptConditional::GetTypeId()
{
    return 0x377EB5AF;
}

// Allocates a general condition on the game heap.
cTunables* cGeneralScriptConditional::Create()
{
    return new (gMainHeap) cGeneralScriptConditional;
}

// Starts with every subroutine choice disabled.
cGosubRandom::cGosubRandom() : cScriptCommand(lbl_8068B7D4)
{
}

// The script choices have no cleanup beyond the common command state.
cGosubRandom::~cGosubRandom()
{
}

// Supplies the random subroutine command's tuning name.
const char* cGosubRandom::GetName()
{
    return "cGosubRandom";
}

// Uses the type hash prepared by the script registry.
unsigned int cGosubRandom::GetTypeId()
{
    return lbl_8068B7D4;
}

// Allocates a random subroutine command on the game heap.
cTunables* cGosubRandom::Create()
{
    return new (gMainHeap) cGosubRandom;
}

// Saves the next track step before entering the selected subroutine.
int cGosubRandom::Update(cScriptCommandContext* context, int track, float, float, float)
{
    context->AdvanceTrackStep(track);
    return 0;
}
