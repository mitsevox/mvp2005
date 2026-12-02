#include "common/script/scriptgoals.h"

#include "common/animation/sceneobject.h"

extern int lbl_8068B870;
extern int lbl_8068B874;
extern int lbl_8068B878;

// Creates an idle command whose settings come from registration and the tuning hooks.
cScriptIdleGoal::cScriptIdleGoal() : cScriptCommand(TYPE_ID)
{
}

// Groups the idle animation's shared tuning choices and the command's style.
void cScriptIdleGoal::Register()
{
    BeginGroup("UrgencySetting");
    AddEnum("Urgency", &lbl_8068B870, "n,l,m,h,snap,");
    EndGroup("UrgencySetting");
    BeginGroup("IntensitySetting");
    AddEnum("Intensity", &lbl_8068B874, "N,L,M,H,HH,");
    EndGroup("IntensitySetting");
    BeginGroup("AccuracySetting");
    AddEnum("Accuracy", &lbl_8068B878,
            "none,v_low,relay,cutoff,low,med,b_touch,b_cover,b_stand,grab_b,high,exact,");
    EndGroup("AccuracySetting");
    AddString("ScriptInfo", 0, 0, "Urgency,Accuracy");
    AddEnum("Style", &mStyle,
            "-,in_f,out_f,in_f_R,out_f_R,casual,rel_ready,pre_ob,p,b,r,lead,c,c_ready,u_call,u_play,coach,", 0);
}

// Allocates a idle command from the game heap.
cTunables* cScriptIdleGoal::Create()
{
    return new (gMainHeap) cScriptIdleGoal;
}

// Starts the reach command with no base destination or speed override.
cScriptReachGoal::cScriptReachGoal() : cScriptCommand(TYPE_ID)
{
    mRotation = 0.0f;
    mStyle = 0;
    mBaseDestination = false;
    mBaseName = 0;
    mSpecifySpeedIntensity = false;
    mSpeedIntensity = 0.0f;
}

// Moves the reach destination onto the field plane and converts the base selection.
void cScriptReachGoal::Slot8()
{
    --mBaseName;
    mDestination.y = 0.0f;
    if (mBaseName < 0)
        mBaseName = 3;
}

// Allocates a reach command from the game heap.
cTunables* cScriptReachGoal::Create()
{
    return new (gMainHeap) cScriptReachGoal;
}

// Starts a run command at full running speed with no special destination.
cScriptRunGoal::cScriptRunGoal() : cScriptCommand(TYPE_ID)
{
    mSpeedPercentage = 1.0f;
    mRunToDugout = false;
    mBaseDestination = false;
    mBaseName = 0;
}

// Moves the run destination onto the field plane and converts the base selection.
void cScriptRunGoal::Slot8()
{
    --mBaseName;
    mDestination.y = 0.0f;
    if (mBaseName < 0)
        mBaseName = 3;
}

// Allocates a run command from the game heap.
cTunables* cScriptRunGoal::Create()
{
    return new (gMainHeap) cScriptRunGoal;
}

// Starts with no marker, no animation reset and zero heading.
cTeleportActor::cTeleportActor() : cScriptCommand(TYPE_ID)
{
    mMarker = 0;
    mUseMarker = false;
    mRotation = gZeroCoord3;
    mForceFlushAnimGoals = false;
}

// Teleport positions and heading need no preparation when their settings are applied.
void cTeleportActor::Slot8()
{
}

// Allocates a teleport command from the game heap.
cTunables* cTeleportActor::Create()
{
    return new (gMainHeap) cTeleportActor;
}
