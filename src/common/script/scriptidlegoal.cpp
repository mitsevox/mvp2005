#include "common/script/scriptidlegoal.h"

#include "common/animation/actiongoal2.h"
#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"

// Creates an idle command whose settings come from registration and the tuning hooks.
cScriptIdleGoal::cScriptIdleGoal() : cScriptCommand(TYPE_ID)
{
}

// Groups the idle animation's shared tuning choices and the command's style.
void cScriptIdleGoal::Register()
{
    BeginGroup("UrgencySetting");
    AddEnum("Urgency", &gIdleUrgency, "n,l,m,h,snap,");
    EndGroup("UrgencySetting");
    BeginGroup("IntensitySetting");
    AddEnum("Intensity", &gIdleIntensity, "N,L,M,H,HH,");
    EndGroup("IntensitySetting");
    BeginGroup("AccuracySetting");
    AddEnum("Accuracy", &gIdleAccuracy,
            "none,v_low,relay,cutoff,low,med,b_touch,b_cover,b_stand,grab_b,high,exact,");
    EndGroup("AccuracySetting");
    AddString("ScriptInfo", 0, 0, "Urgency,Accuracy");
    const char* styles =
        "-,in_f,out_f,in_f_R,out_f_R,casual,rel_ready,pre_ob,p,b,r,lead,c,c_ready,u_call,u_play,coach,";
    AddEnum("Style", &mStyle, styles, 0);
}

// Translates the shared idle tuning choices into this command's movement settings.
void cScriptIdleGoal::OnLoaded(unsigned int nameHash)
{
    ResolveIdleGoalSettings(mUrgency, mIntensity, mAccuracy);
}

// Makes the actor on this track stand in the selected style.
void cScriptIdleGoal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        cPlayerAction* action = player->TakePooledActions(1);
        cStandGoal* goal = action->StartStand();
        goal->SetStartPace(mUrgency);
        goal->SetPace(mIntensity);
        goal->SetAllowance(mAccuracy);
        goal->SetPose(mStyle);
        SubmitScriptAction(player, action);
    }
}

// Allocates an idle command from the game heap.
cTunables* cScriptIdleGoal::Create()
{
    return new (cMemHeap::sMain) cScriptIdleGoal;
}
