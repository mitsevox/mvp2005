// beastglobals.h: cBeastGlobals, the tuning record that holds the game's global switches.
#ifndef BEASTGLOBALS_H
#define BEASTGLOBALS_H

#include "gamelib/tunables.h"

class cSpline;

// Lists the game's loose global settings, mostly debug displays, so they can be tuned like any
// other record. It has no members of its own. The name is EA's, from its type string.
class cBeastGlobals : public cTunables {
public:
    cBeastGlobals();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8(unsigned int nameHash);
};

// Turns a player's rating into the number that the menus show.
extern cSpline gPlayerRatingSpline;

#endif
