#ifndef SCRIPT_COMMAND_H
#define SCRIPT_COMMAND_H

#include "gamelib/tunables.h"

class cScriptCommandContext;

// Shared event names used by script command registration.
extern const char* lbl_8061BE0C;

// Tunable command executed by an entry in a script.
class cScriptCommand : public cTunables {
public:
    cScriptCommand(unsigned int typeId) : cTunables(typeId) {}
    cScriptCommand(const char* name) : cTunables(name) {}
    virtual ~cScriptCommand() {}

    // The script dispatcher calls this when it enters an instruction.
    virtual void Begin(cScriptCommandContext* context, int track, float, float, float);
    // A nonzero return lets the dispatcher advance to the next instruction.
    virtual int Update(cScriptCommandContext* context, int track, float, float, float);
    // The default is one frame of time. Commands may use their own interval.
    virtual float GetRemainingTime(float elapsed);
};

#endif
