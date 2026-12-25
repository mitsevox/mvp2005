#ifndef SCRIPT_PIP_H
#define SCRIPT_PIP_H

#include "common/script/scriptcommand.h"

// Shows a second scene in a small picture over the main one, or takes it away.
class cScriptPIP : public cScriptCommand {
public:
    cScriptPIP();
    // Releases the shared script tuning record.
    virtual ~cScriptPIP() {}
    virtual void Register();
    // Names the picture-in-picture script command.
    virtual const char* GetName() { return "cScriptPIP"; }
    // Identifies picture-in-picture commands in the tuning list.
    virtual unsigned int GetTypeId() { return 0x2C1A5FC6; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float start, float duration, float time);

private:
    bool mVisible;
    unsigned int mMainViewport;
    unsigned int mPIPViewport;
    unsigned int mPIPScriptName;
};

#endif
