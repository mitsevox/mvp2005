#include "scriptconditions.h"
#include "common/animation/chooser.h"
#include <stdio.h>

extern unsigned int lbl_8068B7D4;
extern int lbl_80621528;
extern int lbl_8062152C;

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

// Gives each possible subroutine its own enable flag and script name.
void cGosubRandom::Register()
{
    char label[64];
    for (int i = 0; i < 8; ++i) {
        int number = i + 1;
        sprintf(label, "Script%d", number);
        BeginGroup(label);
        sprintf(label, "UseScript%d", number);
        AddBool(label, &mOptions[i].mEnabled, 0, "0");
        sprintf(label, "ScriptName%d", number);
        AddHash(label, &mOptions[i].mScript, "cScript");
        sprintf(label, "Script%d", number);
        EndGroup(label);
    }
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

// Queues one enabled subroutine, applying the configured choice override when present.
void cGosubRandom::Begin(cScriptCommandContext* context, int, float, float, float)
{
    int count = 0;
    for (int i = 0; i < 8; ++i) {
        if (mOptions[i].mEnabled)
            ++count;
    }

    if (count > 0) {
        int choice = context->mScene->mRandom->Random(count,
            "/mvp2004/source/common/script/gosubrandom.cpp", 92);
        if (lbl_80621528) {
            choice = lbl_8062152C - 1;
            if (choice > count - 1)
                choice = count - 1;
            else if (choice < 0)
                choice = 0;
        }

        int enabled = 0;
        for (int i = 0; i < 8; ++i) {
            if (mOptions[i].mEnabled) {
                if (enabled == choice) {
                    context->mPendingGosub = mOptions[i].mScript;
                    break;
                }
                ++enabled;
            }
        }
    }
}

// Saves the next track step before entering the selected subroutine.
int cGosubRandom::Update(cScriptCommandContext* context, int track, float, float, float)
{
    context->AdvanceTrackStep(track);
    return 0;
}
