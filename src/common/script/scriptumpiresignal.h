#ifndef SCRIPT_UMPIRE_SIGNAL_H
#define SCRIPT_UMPIRE_SIGNAL_H

#include "common/script/scriptcommand.h"

class cScriptUmpireSignal : public cScriptCommand {
public:
    cScriptUmpireSignal();
    // Releases the shared script command.
    virtual ~cScriptUmpireSignal() {}
    virtual void Register();
    // Identifies the umpire command in the command registry.
    virtual const char* GetName() { return "cScriptUmpireSignal"; }
    // Selects the umpire command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xD0D5A56D };
    int mUmpireSignal;    // 0x04: zero leaves the umpire unchanged
};

#endif
