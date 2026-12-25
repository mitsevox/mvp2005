// The sides of the field that a condition can ask the hit for.
const char* gHitSideNames = "LEFTSIDE,RIGHTSIDE,";

#include "common/script/generalscriptconditional.h"

#include "common/ai/physics/ball.h"
#include "common/animation/chooser.h"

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
    AddEnum("HandActor", &mHandActor, gActorNames);
    EndGroup("Handedness");
    BeginGroup("OnPosition");
    AddBool("OnPos", &mOnPos, "", "0");
    AddBool("OnHitDest", &mOnHitDest, "", "0");
    AddEnum("PosActor", &mPosActor, gActorNames);
    AddEnum("Pos", &mPos, gHitSideNames, 0);
    EndGroup("OnPosition");
    BeginGroup("PlayerStarLevel");
    AddBool("OnStarLevel", &mOnStarLevel, "", "0");
    AddEnum("StarLevelActor", &mStarLevelActor, gActorNames);
    AddBool("IsStar", &mIsStar, 0, 0);
    EndGroup("PlayerStarLevel");
    BeginGroup("PlayerStarHead");
    AddBool("OnStarHead", &mOnStarHead, "", "0");
    AddEnum("StarHeadlActor", &mStarHeadActor, gActorNames);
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

// Allocates a general condition on the game heap.
cTunables* cGeneralScriptConditional::Create()
{
    return new (gMainHeap) cGeneralScriptConditional;
}
