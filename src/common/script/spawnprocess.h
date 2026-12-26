#ifndef SPAWN_PROCESS_H
#define SPAWN_PROCESS_H

#include "common/script/scriptcommand.h"
#include "gamelib/gamelib.h"

// The type id: the hash of the name, by which a script file asks for the command.
static unsigned int gSpawnProcessType = HashString("cSpawnProcess", 0);

// Starts another named script in a spare playback context.
class cSpawnProcess : public cScriptCommand {
public:
    cSpawnProcess();
    // Releases the command's tuning record.
    virtual ~cSpawnProcess() {}
    virtual void Register();
    // Names the command that starts another script.
    virtual const char* GetName() { return "cSpawnProcess"; }
    // Uses the script registry's cached command id.
    virtual unsigned int GetTypeId() { return gSpawnProcessType; }
    virtual cTunables* Create();
    // The registered script name requires no adjustment after loading.
    virtual void OnLoaded(unsigned int nameHash) {}
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mScript; // Named script to start.
};

#endif
