#include "common/script/scriptgoals.h"

#include "common/animation/sceneobject.h"

extern const char* lbl_8061BE24;
extern int lbl_8068B870;
extern int lbl_8068B874;
extern int lbl_8068B878;

void ResolveIdleGoalSettings(int& urgency, int& intensity, int& accuracy);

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

// Translates the shared idle tuning choices into this command's movement settings.
void cScriptIdleGoal::Slot8()
{
    ResolveIdleGoalSettings(mUrgency, mIntensity, mAccuracy);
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

// Allocates a teleport command from the game heap.
cTunables* cTeleportActor::Create()
{
    return new (gMainHeap) cTeleportActor;
}
