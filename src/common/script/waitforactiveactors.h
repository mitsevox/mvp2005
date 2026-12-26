#ifndef WAIT_FOR_ACTIVE_ACTORS_H
#define WAIT_FOR_ACTIVE_ACTORS_H

#include "common/script/scriptcommand.h"

class cWaitForActiveActors : public cScriptCommand {
public:
    cWaitForActiveActors();
    // Releases the inherited script command.
    virtual ~cWaitForActiveActors() {}
    virtual void Register();
    // Gives the actor-wait command its registered name.
    virtual const char* GetName() { return "cWaitForActiveActors"; }
    // Identifies the actor-wait command in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xDC217F0C };
    bool mWaitForSpecificActor;     // 0x04: selects one actor
    int mWaitActor;                // 0x08: identifies the actor when requested
};

#endif
