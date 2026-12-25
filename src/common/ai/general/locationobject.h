// Location tuning records used by the stadium's named position markers.
#ifndef LOCATIONOBJECT_H
#define LOCATIONOBJECT_H

#include "gamelib/tunables.h"
#include "realcore/realmath.h"

// Named cLocationObject in the retail reflection table.
class cLocationObject : public cTunables {
public:
    cLocationObject();
    virtual void Register();
    // Names the position record for the tuning system.
    virtual const char* GetName() { return sName; }
    // Identifies the record type used for stadium marker lookups.
    virtual unsigned int GetTypeId() { return 0x149EF3D8; }
    virtual cTunables* Create();

    // Looks up a registered position by its tuning name hash.
    static cLocationObject* Find(unsigned int nameHash);

    // Copies the registered coordinate for callers placing stadium objects.
    COORD3 GetPosition() const { return mPosition; }

    COORD3 mPosition; // 0x04, registered as X, Y and Z
    float mRotation;  // 0x10, degrees

private:
    static const char* sName;
};

#endif
