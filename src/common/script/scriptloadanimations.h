#ifndef SCRIPT_LOAD_ANIMATIONS_H
#define SCRIPT_LOAD_ANIMATIONS_H

#include "common/script/scriptcommand.h"

// Requests the animation banks named by the script.
class cScriptLoadAnimations : public cScriptCommand {
public:
    cScriptLoadAnimations();
    // Cleans up the shared command state.
    virtual ~cScriptLoadAnimations() {}
    virtual void Register();
    // Gives the animation-bank command its registered name.
    virtual const char* GetName() { return "cScriptLoadAnimations"; }
    // Identifies the animation-bank command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x339C4BD0; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    char mBankToLoad[3][10];     // Three nine-character names plus terminators.
};

#endif
