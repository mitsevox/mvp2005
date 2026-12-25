#ifndef GOTO_H
#define GOTO_H

#include "common/script/scriptcommand.h"

// Queues a transfer to a named script.
class cGoto : public cScriptCommand {
public:
    cGoto();
    // Cleans up the shared command state.
    virtual ~cGoto() {}
    virtual void Register();
    // Gives the transfer command its registered name.
    virtual const char* GetName() { return "cGoto"; }
    // Identifies the transfer command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x0F275081; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext* context, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mScript;       // Registered script name hash.
};

#endif
