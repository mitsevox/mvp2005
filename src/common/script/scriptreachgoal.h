#ifndef SCRIPT_REACH_GOAL_H
#define SCRIPT_REACH_GOAL_H

#include "common/script/scriptcommand.h"
#include "realcore/realmath.h"

// The ways a player can move to the place, one for each style of the move goal.
const char* gMoveStyleNames =
    "normal,cover,tag,pre_o-b,advance,-,-,dugout_L,dugout_R,retreat,ret2lea,feet_f,feet_fL,feet_fR,"
    "head_fL,head_fR,head_f,overrun,round,short,norm_md,-,tag_dbl_p,tag_dbl_cas,tag_frm_catch,"
    "stop_frm_catch,?,";

// Moves the actor to a scripted reach destination.
class cScriptReachGoal : public cScriptCommand {
public:
    cScriptReachGoal();
    // Releases the command's shared tuning record.
    virtual ~cScriptReachGoal() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cScriptReachGoal"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x88EC4E63 };
    COORD3 mDestination;           // +0x04: authored destination
    float mRotation;               // +0x10: authored rotation in degrees
    int mStyle;                    // +0x14: registered movement style
    bool mBaseDestination;         // +0x18: use a base as the destination
    int mBaseName;                 // +0x1C: authored base selection
    bool mSpecifySpeedIntensity;   // +0x20: override the goal speed intensity
    float mSpeedIntensity;         // +0x24: authored speed intensity
};

#endif
