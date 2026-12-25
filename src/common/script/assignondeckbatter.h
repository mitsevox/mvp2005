#ifndef ASSIGN_ON_DECK_BATTER_H
#define ASSIGN_ON_DECK_BATTER_H

#include "common/script/scriptcommand.h"

// Sends the next batter out to the on-deck circle.
class cAssignOnDeckBatter : public cScriptCommand {
public:
    cAssignOnDeckBatter();
    // Releases the shared script command.
    virtual ~cAssignOnDeckBatter() {}
    // An on-deck assignment has no authored settings.
    virtual void Register() {}
    // Identifies the on-deck assignment in the command registry.
    virtual const char* GetName() { return "cAssignOnDeckBatter"; }
    // Selects the on-deck assignment by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x0554CC43 };
};

#endif
