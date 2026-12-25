#ifndef SCRIPT_COMMAND_H
#define SCRIPT_COMMAND_H

#include "gamelib/tunables.h"

// Turns an angle in degrees into radians.
#define DEG_TO_RAD(degrees) ((degrees) * 0.017453294f)

class cScriptCommandContext;
struct TimelineEvent;

// The lists the commands offer in the script editor: the actors, the umpire's signals and the events,
// and the game event behind each of those.
extern const char* gActorNames;
extern const char* gUmpireSignalNames;
extern int gScriptEventTypes[33];
extern const char* gScriptEventNames;
// The event picked in the debug menu.
TimelineEvent* GetCurrentScriptEvent();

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
