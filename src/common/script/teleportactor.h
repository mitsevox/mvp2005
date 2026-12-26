#ifndef TELEPORT_ACTOR_H
#define TELEPORT_ACTOR_H

#include "common/script/scriptcommand.h"
#include "realcore/realmath.h"

// Places the script actor at coordinates or relative to a named field marker.
class cTeleportActor : public cScriptCommand {
public:
    cTeleportActor();
    // Releases the command's shared tuning record.
    virtual ~cTeleportActor() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cTeleportActor"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xEE89A570 };
    char mPad04[8];                 // +0x04: unresolved command prefix
    bool mUseMarker;                // +0x0C: resolve a named field marker
    bool mForceFlushAnimGoals;      // +0x10: clear the actor's animation goals before moving
    unsigned int mMarker;          // +0x14: hashed marker name
    COORD3 mDestination;           // +0x18: authored position or marker offset
    COORD3 mRotation;              // +0x24: the Y component supplies the authored heading
};

#endif
