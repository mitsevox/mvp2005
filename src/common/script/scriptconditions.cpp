#include "scriptconditions.h"
#include "common/ai/physics/ball.h"
#include "common/animation/chooser.h"
#include "common/script/scriptstatics.h"
#include <stdio.h>

extern bool gOverRideCameraSelection;
extern int gCameraSelection;
extern const char* lbl_8061BD80;
extern const char* lbl_8061BE1C;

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
        if (context->mScene->RandomFloat(1.0f,
                "/mvp2004/source/common/script/actorscriptconditional.cpp", 54) < mOddsValue)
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

// Exposes the checks, one group each, and the commands to run when the chosen check passes.
void cGeneralScriptConditional::Register()
{
    BeginGroup("Odds");
    AddBool("OnOdds", &mOnOdds, "", "0");
    AddFloat("OddsValue", &mOddsValue, "0,1,0.01", 0);
    EndGroup("Odds");
    BeginGroup("Handedness");
    AddBool("OnHandedness", &mOnHandedness, "", "0");
    AddEnum("Hand", &mHand, "LEFT,RIGHT");
    AddEnum("HandActor", &mHandActor, lbl_8061BD80);
    EndGroup("Handedness");
    BeginGroup("OnPosition");
    AddBool("OnPos", &mOnPos, "", "0");
    AddBool("OnHitDest", &mOnHitDest, "", "0");
    AddEnum("PosActor", &mPosActor, lbl_8061BD80);
    AddEnum("Pos", &mPos, lbl_8061BE1C, 0);
    EndGroup("OnPosition");
    BeginGroup("PlayerStarLevel");
    AddBool("OnStarLevel", &mOnStarLevel, "", "0");
    AddEnum("StarLevelActor", &mStarLevelActor, lbl_8061BD80);
    AddBool("IsStar", &mIsStar, 0, 0);
    EndGroup("PlayerStarLevel");
    BeginGroup("PlayerStarHead");
    AddBool("OnStarHead", &mOnStarHead, "", "0");
    AddEnum("StarHeadlActor", &mStarHeadActor, lbl_8061BD80);
    AddBool("IsStarHead", &mIsStarHead, 0, 0);
    EndGroup("PlayerStarHead");
    BeginGroup("Dugout");
    AddBool("OnDugout", &mOnDugout, "", "0");
    AddBool("IsHomeDugout", &mIsHomeDugout, 0, 0);
    EndGroup("Dugout");
    BeginGroup("Controller");
    AddBool("OnOffensiveController", &mOnOffensiveController, "", "0");
    AddBool("IsHuman", &mIsHuman, 0, 0);
    EndGroup("Controller");
    AddParsable("linearscript", "funclist", &mSequence,
        "cGoto,cGosub,cPause,cDebugPrint,cGeneralScriptConditional,cSetCamera,cLoop,cWait,cScriptReplay,"
        "cBlendCameras,cWaitForActiveActors,cSimToEndOfPlay,cAssignOnDeckBatter,cTransitionWipe,"
        "cScriptStopSavingReplay,cSpawnProcess,cSetDepthOfField,cScriptLoadAnimations,cScriptViewport,"
        "cGosubRandom,cPlayManagerArgumentScript");
    AddString("ScriptInfo", 0, 0, "OnOdds,OddsValue,OnHandedness,OnPos,OnHitDest");
}

// Runs the nested commands when the first check the script turned on passes. The field's two sides
// are the ones the ball was hit to, or the actor stands on, split down its middle.
void cGeneralScriptConditional::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    int passed = 0;
    if (mOnHandedness) {
        cPlayer* actor = context->FindActor(mHandActor);
        if (actor)
            passed = mHand == (actor->SceneSlot4() == false);
    } else if (mOnOdds) {
        if (context->mScene->RandomFloat(1.0f,
                "/mvp2004/source/common/script/generalscriptconditional.cpp", 175) < mOddsValue)
            passed = 1;
    } else if (mOnHitDest) {
        float azimuth, elevation, speed;
        context->mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
        switch (mPos) {
        case 0:
            if (azimuth > DEG_TO_RAD(45.0f))
                passed = 1;
            break;
        case 1:
            if (azimuth < DEG_TO_RAD(45.0f))
                passed = 1;
            break;
        }
    } else if (mOnPos) {
        COORD3 position = gZeroCoord3;
        position = context->FindActor(mPosActor)->GetPose()->GetPosition();
        switch (mPos) {
        case 0:
            if (position.x > position.z)
                passed = 1;
            break;
        case 1:
            if (position.x < position.z)
                passed = 1;
            break;
        }
    } else if (mOnStarLevel) {
        cPlayer* actor = context->FindActor(mStarLevelActor);
        if (actor && actor->Unk8023F1EC() == mIsStar)
            passed = 1;
    } else if (mOnStarHead) {
        cPlayer* actor = context->FindActor(mStarHeadActor);
        if (actor && actor->HasOwnFace() == mIsStarHead)
            passed = 1;
    } else if (mOnDugout) {
        if (context->mPlayback->mTeam == 0) {
            if (mIsHomeDugout)
                passed = 1;
        } else {
            if (!mIsHomeDugout)
                passed = 1;
        }
    } else if (mOnOffensiveController) {
        if (context->mScene->GetControllerSlot(3) == -1) {
            if (!mIsHuman)
                passed = 1;
        } else {
            if (mIsHuman)
                passed = 1;
        }
    }
    if (passed)
        context->StartTrackSequence(track, &mSequence);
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
cGosubRandom::cGosubRandom() : cScriptCommand(gGosubRandomType)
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
    return gGosubRandomType;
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
        if (gOverRideCameraSelection) {
            choice = gCameraSelection - 1;
            choice = CLAMP(choice, 0, count - 1);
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
