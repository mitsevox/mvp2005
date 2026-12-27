#include "common/script/scriptwaitgoal.h"

#include "common/animation/chooser.h"
#include "common/script/scriptrecord.h"

// Starts with zero wait bounds and no selected delay.
cScriptWaitGoal::cScriptWaitGoal() : cScriptCommand(0x243A95F5)
{
    mMinSeconds = 0.0f;
    mMaxSeconds = 0.0f;
    mSeconds = 0.0f;
}

// Gives script authors limits for the randomly selected wait duration.
void cScriptWaitGoal::Register()
{
    AddFloat("MinSeconds", &mMinSeconds, "0,60,.01", 0);
    AddFloat("MaxSeconds", &mMaxSeconds, "0,60,.01", 0);
    AddString("ScriptInfo", 0, 0, "MinSeconds,MaxSeconds");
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
        action->StartWait()->SetLength(mSeconds);
        SubmitScriptAction(player, action);
    }
}

// Allocates a new wait goal on the game heap.
cTunables* cScriptWaitGoal::Create()
{
    return new (cMemHeap::sMain) cScriptWaitGoal;
}
