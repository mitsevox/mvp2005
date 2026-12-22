#include "common/script/scriptgoals.h"

#include "common/ai/bench/benchai.h"
#include "common/ai/general/locationobject.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/sceneobject.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptflow.h"

extern const char* lbl_8061BE24;
extern int lbl_8068B870;
extern int lbl_8068B874;
extern int lbl_8068B878;

void ResolveIdleGoalSettings(int& urgency, int& intensity, int& accuracy);

// Sends a run goal to a side's dugout.
extern "C" cMovementGoal4* fn_8028EE4C(cMovementGoal4* goal, int side, int);
// Places a player, turned to the heading when one is given.
extern "C" void fn_80299B98(cPlayer* player, const COORD3& point, const float* heading);

// Creates an idle command whose settings come from registration and the tuning hooks.
cScriptIdleGoal::cScriptIdleGoal() : cScriptCommand(TYPE_ID)
{
}

// Turns the choices the script editor shows into the values the idle goal takes.
void ResolveIdleGoalSettings(int& urgency, int& intensity, int& accuracy)
{
    switch (lbl_8068B870) {
    case 0:
        urgency = 1;
        break;
    case 2:
        urgency = 3;
        break;
    case 1:
    default:
        urgency = 2;
        break;
    }
    switch (lbl_8068B874) {
    case 0:
        intensity = 1;
        break;
    case 2:
        intensity = 3;
        break;
    case 1:
    default:
        intensity = 2;
        break;
    }
    switch (lbl_8068B878) {
    case 0:
        accuracy = 4;
        break;
    case 1:
    default:
        accuracy = 5;
        break;
    case 2:
        accuracy = 10;
        break;
    }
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
    const char* styles =
        "-,in_f,out_f,in_f_R,out_f_R,casual,rel_ready,pre_ob,p,b,r,lead,c,c_ready,u_call,u_play,coach,";
    AddEnum("Style", &mStyle, styles, 0);
}

// Translates the shared idle tuning choices into this command's movement settings.
void cScriptIdleGoal::Slot8()
{
    ResolveIdleGoalSettings(mUrgency, mIntensity, mAccuracy);
}

// Makes the actor on this track stand in the selected style.
void cScriptIdleGoal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        cPlayerAction* action = player->TakePooledActions(1);
        cActionGoalUnk2* goal = action->StartStand();
        goal->SetUnk34(mUrgency);
        goal->SetUnk38(mIntensity);
        goal->SetUnk40(mAccuracy);
        fn_80287DB8(goal, mStyle);
        SubmitScriptAction(player, action);
    }
}

// Allocates an idle command from the game heap.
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

// Releases the command's shared tuning record.
cScriptReachGoal::~cScriptReachGoal()
{
}

// Registers the reach destination, optional speed override, and facing.
void cScriptReachGoal::Register()
{
    BeginGroup("Destination");
    AddFloat("DEST_X", &mDestination.x, "-10000,10000,.1", 0);
    AddFloat("DEST_Y", &mDestination.y, "-10000,10000,.1", 0);
    AddFloat("DEST_Z", &mDestination.z, "-10000,10000,.1", 0);
    AddLabel("GetXYZFromCamera", "DEST_X#DEST_Y#DEST_Z");
    AddLabel("SetCameraXYZ", "DEST_X#DEST_Y#DEST_Z");
    BeginGroup("Base");
    AddBool("BaseDest", &mBaseDestination, "", "0");
    AddEnum("BaseName", &mBaseName, "Home,First,Second,Third");
    EndGroup("Base");
    EndGroup("Destination");
    BeginGroup("SpeedIntensity");
    AddBool("SpecifySpeedIntensity", &mSpecifySpeedIntensity, "", "0");
    AddFloat("SpeedIntensityValue", &mSpeedIntensity, "0,1,0.01", "0");
    EndGroup("SpeedIntensity");
    BeginGroup("Facing Rotation");
    AddFloat("Rotation", &mRotation, "-360,360,.1", 0);
    AddLabel("GetDebugPlayerRot", "Rotation");
    AddLabel("SetDebugPlayerRot", "Rotation");
    EndGroup("Facing Rotation");
    AddEnum("Style", &mStyle, lbl_8061BE24, 0);
    AddString("ScriptInfo", 0, 0, "DEST_X,DEST_Y,DEST_Z  Rotation");
}

// Moves the reach destination onto the field plane and converts the base selection.
void cScriptReachGoal::Slot8()
{
    --mBaseName;
    mDestination.y = 0.0f;
    if (mBaseName < 0)
        mBaseName = 3;
}

// Sends the actor on this track to the destination, to arrive in the selected style and facing.
void cScriptReachGoal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        cPlayerAction* action = player->TakePooledActions(1);
        cMoveGoal* goal = action->StartMove();
        if (mBaseDestination)
            goal->SetBase(mBaseName);
        else
            goal->SetDestination(mDestination);
        COORD3 direction = HeadingDirection(DEG_TO_RAD(mRotation));
        goal->SetDirection(direction);
        if (mStyle == 26)
            goal->SetMode(0);
        else
            goal->SetMode(mStyle);
        if (mSpecifySpeedIntensity)
            goal->SetUnk74(mSpeedIntensity);
        goal->SetUnk38(3);
        SubmitScriptAction(player, action);
    }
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

// Releases the command's shared tuning record.
cScriptRunGoal::~cScriptRunGoal()
{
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
void cScriptRunGoal::Slot8()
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
        cMovementGoal4* goal = action->StartMovement4();
        goal->SetUnk54(mSpeedPercentage);
        goal->SetUnk34(1);
        if (mRunToDugout) {
            fn_8028EE4C(goal, player->mInt708, 0);
            goal->EnableFlag13();
        } else if (mBaseDestination) {
            goal->SetBase(mBaseName);
        } else {
            goal->SetDestination(mDestination);
        }
        SubmitScriptAction(player, action);
        player->ClientSlot13();
    }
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

// Releases the command's shared tuning record.
cTeleportActor::~cTeleportActor()
{
}

// Registers the destination details and the option to clear animation goals.
void cTeleportActor::Register()
{
    BeginGroup("SetLocations");
    AddHash("Marker", &mMarker, "cLocationObject");
    AddBool("UseMarker", &mUseMarker, 0, 0);
    EndGroup("SetLocations");
    AddFloat("X", &mDestination.x, "-10000,10000,.1", 0);
    AddFloat("Y", &mDestination.y, "-10000,10000,.1", 0);
    AddFloat("Z", &mDestination.z, "-10000,10000,.1", 0);
    AddLabel("GetXYZFromCamera", "X#Y#Z");
    AddLabel("SetCameraXYZ", "X#Y#Z");
    AddFloat("Rotation", &mRotation.y, "-360,360,.1", 0);
    AddLabel("GetDebugPlayerRot", "Rotation");
    AddLabel("SetDebugPlayerRot", "Rotation");
    AddBool("ForceFlushAnimGoals", &mForceFlushAnimGoals, "", "0");
    AddString("ScriptInfo", 0, 0, "UseMarker,Marker,SetHeading");
}

// Teleport positions and heading need no preparation when their settings are applied.
void cTeleportActor::Slot8()
{
}

// Puts the actor on this track at the coordinates, or at an offset from the named marker.
void cTeleportActor::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        if (mForceFlushAnimGoals)
            player->SetActions(0, 0);
        if (mUseMarker) {
            cLocationObject* marker = cLocationObject::Find(mMarker);
            if (!marker) {
                fn_80299B98(player, gZeroCoord3, 0);
            } else {
                COORD3 position = marker->GetPosition();
                AddTo(position, mDestination);
                float heading = DEG_TO_RAD(marker->mRotation);
                fn_80299B98(player, position, &heading);
            }
        } else {
            float heading = DEG_TO_RAD(mRotation.y);
            fn_80299B98(player, mDestination, &heading);
        }
    }
}

// Allocates a teleport command from the game heap.
cTunables* cTeleportActor::Create()
{
    return new (gMainHeap) cTeleportActor;
}
