// The ways a player can move to the place, one for each style of the move goal.
const char* gMoveStyleNames =
    "normal,cover,tag,pre_o-b,advance,-,-,dugout_L,dugout_R,retreat,ret2lea,feet_f,feet_fL,feet_fR,"
    "head_fL,head_fR,head_f,overrun,round,short,norm_md,-,tag_dbl_p,tag_dbl_cas,tag_frm_catch,"
    "stop_frm_catch,?,";

#include "common/script/scriptreachgoal.h"

#include "common/ai/general/locationobject.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/sceneobject.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptflow.h"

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
    AddEnum("Style", &mStyle, gMoveStyleNames, 0);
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
