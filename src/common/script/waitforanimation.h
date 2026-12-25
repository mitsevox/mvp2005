#ifndef WAIT_FOR_ANIMATION_H
#define WAIT_FOR_ANIMATION_H

#include "common/script/scriptcommand.h"

// Waits for the current actor animation.
class cWaitForAnimation : public cScriptCommand {
public:
    cWaitForAnimation();
    // Cleans up the shared command state.
    virtual ~cWaitForAnimation() {}
    virtual void Register();
    // Gives the animation wait its registered name.
    virtual const char* GetName() { return "cWaitForAnimation"; }
    // Identifies the animation wait in the tuning list.
    virtual unsigned int GetTypeId() { return 0x3C5D0164; }
    virtual cTunables* Create();
    virtual int Update(cScriptCommandContext*, int, float, float, float);
};

#endif
