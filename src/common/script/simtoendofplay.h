#ifndef SIM_TO_END_OF_PLAY_H
#define SIM_TO_END_OF_PLAY_H

#include "common/script/scriptcommand.h"
#include "gamelib/gamelib.h"

// The type id: the hash of the name, by which a script file asks for the command.
static unsigned int gSimToEndOfPlayType = HashString("cSimToEndOfPlay", 0);

// Requests simulation through the end of the current play.
class cSimToEndOfPlay : public cScriptCommand {
public:
    cSimToEndOfPlay();
    // Releases the command's tuning record.
    virtual ~cSimToEndOfPlay() {}
    // End-of-play simulation uses the current scene state and has no settings.
    virtual void Register() {}
    // Names the end-of-play simulation command.
    virtual const char* GetName() { return "cSimToEndOfPlay"; }
    // Uses the script registry's cached command id.
    virtual unsigned int GetTypeId() { return gSimToEndOfPlayType; }
    virtual cTunables* Create();
    // The command has no loaded values to adjust.
    virtual void OnLoaded(unsigned int nameHash) {}
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
};

#endif
