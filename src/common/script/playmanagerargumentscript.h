#ifndef PLAY_MANAGER_ARGUMENT_SCRIPT_H
#define PLAY_MANAGER_ARGUMENT_SCRIPT_H

#include "common/script/scriptcommand.h"

extern unsigned int gPlayManagerArgumentScriptType;

// Receives the existing argument-script action from the play manager.
class cPlayManagerArgumentScript : public cScriptCommand {
public:
    cPlayManagerArgumentScript();
    // Releases the command's tuning record.
    virtual ~cPlayManagerArgumentScript() {}
    // The play manager supplies the arguments at execution.
    virtual void Register() {}
    // Names the play manager argument command.
    virtual const char* GetName() { return "cPlayManagerArgumentScript"; }
    // Reports the cached argument command id.
    virtual unsigned int GetTypeId() { return gPlayManagerArgumentScriptType; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
};

#endif
