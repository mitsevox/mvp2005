// Location tuning records used by the stadium's named position markers.
#ifndef LOCATIONOBJECT_H
#define LOCATIONOBJECT_H

#include "gamelib/tunables.h"
#include "realcore/realmath.h"

// Named cLocationObject in the retail reflection table.
class cLocationObject : public cTunables {
public:
    cLocationObject();
    virtual ~cLocationObject();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    // Looks up a registered position by its tuning name hash.
    static cLocationObject* Find(unsigned int nameHash);

    // Copies the registered coordinate for callers placing stadium objects.
    COORD3 GetPosition() const { return mPosition; }

    COORD3 mPosition; // 0x04, registered as X, Y and Z
    float mRotation;  // 0x10, degrees
};

#endif
