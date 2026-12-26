#ifndef SCRIPT_IDLE_GOAL_H
#define SCRIPT_IDLE_GOAL_H

#include "common/script/scriptcommand.h"

// Sets the animation style and movement rules for a scripted idle.
class cScriptIdleGoal : public cScriptCommand {
public:
    cScriptIdleGoal();
    // Releases the command's shared tuning record.
    virtual ~cScriptIdleGoal() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cScriptIdleGoal"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x257FB23E };
    int mUrgency;                  // +0x04: urgency applied to the idle goal
    int mIntensity;                // +0x08: intensity applied to the idle goal
    int mAccuracy;                 // +0x0C: accuracy applied to the idle goal
    int mStyle;                    // +0x10: registered idle animation style
};

#endif
