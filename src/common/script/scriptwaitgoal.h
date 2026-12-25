#ifndef SCRIPT_WAIT_GOAL_H
#define SCRIPT_WAIT_GOAL_H

#include "common/script/scriptcommand.h"

// Sets a randomly chosen wait goal between two configured durations.
class cScriptWaitGoal : public cScriptCommand {
public:
    cScriptWaitGoal();
    // Releases the wait goal through the common command destructor.
    virtual ~cScriptWaitGoal() {}
    virtual void Register();
    // Names the wait goal for script records.
    virtual const char* GetName() { return "cScriptWaitGoal"; }
    // Identifies the wait goal in the tuning list.
    virtual unsigned int GetTypeId() { return 0x243A95F5; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    float mMinSeconds;          // Registered low end of the duration.
    float mMaxSeconds;          // Registered high end of the duration.
    float mSeconds;             // Duration selected when the command begins.
};

#endif
