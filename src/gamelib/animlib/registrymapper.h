// registrymapper.h: how a table by name finds its tuning records. The file name and the names are
// ours (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_REGISTRYMAPPER_H
#define GAMELIB_ANIMLIB_REGISTRYMAPPER_H

#include "gamelib/corelib/hashtable.h"
#include "gamelib/tunables.h"

// Supplies the tuning registry's resolved graph key for each stored connection.
class cAnimationRegistryMapper : public cHashTableHashMapper {
public:
    cAnimationRegistryMapper() {}
    virtual ~cAnimationRegistryMapper() {}
    virtual unsigned int Remap(unsigned int hash) { return cTunablesList::Get()->FindValue(hash); }
};

#endif
