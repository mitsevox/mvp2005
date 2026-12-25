#ifndef ACTOR_SCRIPT_CONDITIONAL_H
#define ACTOR_SCRIPT_CONDITIONAL_H

#include "common/script/scriptcommand.h"
#include "common/script/scriptcommandcontext.h"

// Starts an actor's nested sequence when a configured odds check succeeds.
class cActorScriptConditional : public cScriptCommand {
public:
    cActorScriptConditional();
    // Releases the nested sequence when the actor command is discarded.
    virtual ~cActorScriptConditional() {}
    virtual void Register();
    // Supplies the actor condition's tuning name.
    virtual const char* GetName() { return "cActorScriptConditional"; }
    // Identifies actor conditions in the tuning registry.
    virtual unsigned int GetTypeId() { return 0x323DA6EA; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    bool mOnOdds;
    float mOddsValue;
    cScriptTrackSequence mSequence;
};

#endif
