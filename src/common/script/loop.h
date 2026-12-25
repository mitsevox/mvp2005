#ifndef LOOP_H
#define LOOP_H

#include "common/script/scriptcommand.h"

// Restarts the current script track.
class cLoop : public cScriptCommand {
public:
    cLoop();
    // Cleans up the shared command state.
    virtual ~cLoop() {}
    virtual void Register();
    // Gives the loop command its registered name.
    virtual const char* GetName() { return "cLoop"; }
    // Identifies the loop command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x0F2A0DC2; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext* context, int track, float, float, float);
};

#endif
