#ifndef SCRIPT_VIEWPORT_H
#define SCRIPT_VIEWPORT_H

#include "common/script/scriptcommand.h"

// Shows the view in one of the named screen areas, or hides it.
class cScriptViewport : public cScriptCommand {
public:
    cScriptViewport();
    // Releases the script tuning record for this viewport command.
    virtual ~cScriptViewport() {}
    virtual void Register();
    // Names the viewport script command.
    virtual const char* GetName() { return "cScriptViewport"; }
    // Identifies the viewport command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x96C2CBDD; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    bool mVisible;
    unsigned int mViewport;
};

#endif
