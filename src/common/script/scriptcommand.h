#ifndef SCRIPT_COMMAND_H
#define SCRIPT_COMMAND_H

#include "gamelib/tunables.h"

// Turns an angle in degrees into radians.
#define DEG_TO_RAD(degrees) ((degrees) * 0.017453294f)

class cScriptCommandContext;
struct TimelineEvent;

// Shared event names used by script command registration.
extern const char* lbl_8061BE0C;
// The game event behind each of those names.
extern const int lbl_8061BD88[33];
// The event picked in the debug menu.
extern "C" const TimelineEvent* fn_8033ACE8();

// Tunable command executed by an entry in a script.
class cScriptCommand : public cTunables {
public:
    cScriptCommand(unsigned int typeId) : cTunables(typeId) {}
    cScriptCommand(const char* name) : cTunables(name) {}
    virtual ~cScriptCommand() {}

    // The script dispatcher calls this when it enters an instruction.
    virtual void Begin(cScriptCommandContext* context, int track, float, float, float) {}
    // A nonzero return lets the dispatcher advance to the next instruction.
    virtual int Update(cScriptCommandContext* context, int track, float, float, float) { return 1; }
    // The default is one frame of time. Commands may use their own interval.
    virtual float GetRemainingTime(float elapsed) { return 1.0f / 60.0f; }
};

#endif
