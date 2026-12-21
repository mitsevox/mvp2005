#include "scriptflow.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// Sets how long a wait goal lasts, in seconds.
extern "C" void fn_802A2DC0(cMovementRequest* goal, float seconds);

// Starts with zero wait bounds and no selected delay.
cScriptWaitGoal::cScriptWaitGoal() : cScriptCommand(0x243A95F5)
{
    mMinSeconds = 0.0f;
    mMaxSeconds = 0.0f;
    mSeconds = 0.0f;
}

// Cleans up the shared command state.
cScriptWaitGoal::~cScriptWaitGoal()
{
}

// Gives script authors limits for the randomly selected wait duration.
void cScriptWaitGoal::Register()
{
    AddFloat("MinSeconds", &mMinSeconds, "0,60,.01", 0);
    AddFloat("MaxSeconds", &mMaxSeconds, "0,60,.01", 0);
    AddString("ScriptInfo", 0, 0, "MinSeconds,MaxSeconds");
}

// Gives the wait goal its registered name.
const char* cScriptWaitGoal::GetName()
{
    return "cScriptWaitGoal";
}

// Identifies the wait goal in the tuning list.
unsigned int cScriptWaitGoal::GetTypeId()
{
    return 0x243A95F5;
}

// Picks a time between the limits and makes the actor on this track wait that long.
void cScriptWaitGoal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    float range = mMaxSeconds - mMinSeconds > 0.0f ? mMaxSeconds - mMinSeconds : 0.0f;
    mSeconds = context->mScene->RandomFloat(range,
        "/mvp2004/source/common/script/scriptwaitgoal.cpp", 51) + mMinSeconds;
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        cPlayerAction* action = player->TakePooledActions(1);
        fn_802A2DC0(action->StartWait(), mSeconds);
        SubmitScriptAction(player, action);
    }
}

// Allocates a new wait goal on the game heap.
cTunables* cScriptWaitGoal::Create()
{
    return new (gMainHeap) cScriptWaitGoal;
}
