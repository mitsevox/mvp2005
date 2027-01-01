#include "common/script/scriptrungoal.h"

#include "common/ai/bench/benchai.h"
#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"

// Starts a run command at full running speed with no special destination.
cScriptRunGoal::cScriptRunGoal() : cScriptCommand(TYPE_ID)
{
    mSpeedPercentage = 1.0f;
    mRunToDugout = false;
    mBaseDestination = false;
    mBaseName = 0;
}

// Registers the run destination, which can be a point, base or dugout.
void cScriptRunGoal::Register()
{
    BeginGroup("SpeedIntensity");
    AddFloat("SpeedPercentage", &mSpeedPercentage, "0.0, 1.0, 0.1", "1");
    EndGroup("SpeedIntensity");
    BeginGroup("DugoutDest");
    AddBool("RunToDugout", &mRunToDugout, "", "0");
    EndGroup("DugoutDest");
    BeginGroup("Position");
    AddFloat("X", &mDestination.x, "-10000,10000,.1", 0);
    AddFloat("Y", &mDestination.y, "-10000,10000,.1", 0);
    AddFloat("Z", &mDestination.z, "-10000,10000,.1", 0);
    AddLabel("GetXYZFromCamera", "X#Y#Z");
    AddLabel("SetCameraXYZ", "X#Y#Z");
    EndGroup("Position");
    BeginGroup("BaseDest");
    AddBool("Base", &mBaseDestination, "", "0");
    AddEnum("BaseName", &mBaseName, "Home,First,Second,Third");
    EndGroup("BaseDest");
    AddString("ScriptInfo", 0, 0, "X,Y,Z  ");
}

// Moves the run destination onto the field plane and converts the base selection.
void cScriptRunGoal::OnLoaded(unsigned int nameHash)
{
    --mBaseName;
    mDestination.y = 0.0f;
    if (mBaseName < 0)
        mBaseName = 3;
}

// Sends the actor on this track running, or everyone in a dugout when the track names one.
void cScriptRunGoal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    int selector = context->GetTrackActorSelector(track);
    if (selector == SCRIPTACTOR_ENTIRE_HOME_DUGOUT) {
        cBenchAI* bench = context->mScene->mUnk700->mBenchAI;
        for (int i = 0; i < 8; ++i)
            StartRun(bench->GetPlayer(0, i));
    } else if (selector == SCRIPTACTOR_ENTIRE_AWAY_DUGOUT) {
        cBenchAI* bench = context->mScene->mUnk700->mBenchAI;
        for (int i = 0; i < 8; ++i)
            StartRun(bench->GetPlayer(1, i));
    } else {
        StartRun(context->GetTrackPlayer(track));
    }
}

// Gives one player the run to the dugout, the base or the point.
void cScriptRunGoal::StartRun(cPlayer* player)
{
    if (player) {
        cPlayerAction* action = player->TakePooledActions(1);
        cRunGoal* goal = action->StartMovement4();
        goal->SetSpeedScale(mSpeedPercentage);
        goal->SetStartPace(1);
        if (mRunToDugout) {
            goal->SetDugoutDestination(player->mInt708, 0);
            goal->EnableFlag13();
        } else if (mBaseDestination) {
            goal->SetBase(mBaseName);
        } else {
            goal->SetDestination(mDestination);
        }
        SubmitScriptAction(player, action);
        player->RefreshClient();
    }
}

// Allocates a run command from the game heap.
cTunables* cScriptRunGoal::Create()
{
    return new (cMemHeap::sMain) cScriptRunGoal;
}
