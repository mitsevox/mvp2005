#ifndef GOSUB_H
#define GOSUB_H

#include "common/script/scriptcommand.h"

// Queues a named script as a subroutine.
class cGosub : public cScriptCommand {
public:
    cGosub();
    // Cleans up the shared command state.
    virtual ~cGosub() {}
    virtual void Register();
    // Gives the subroutine command its registered name.
    virtual const char* GetName() { return "cGosub"; }
    // Identifies the subroutine command in the tuning list.
    virtual unsigned int GetTypeId() { return 0xF4115D88; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext* context, int, float, float, float);
    virtual int Update(cScriptCommandContext* context, int track, float, float, float);

private:
    unsigned int mScript;       // Registered script name hash.
};

#endif
