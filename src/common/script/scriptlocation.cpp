#include "common/ai/general/locationobject.h"
#include "common/animation/sceneobject.h"

extern const char* lbl_8061BE10;

// Starts a new stadium marker at the origin with no rotation.
cLocationObject::cLocationObject() : cTunables(0x149EF3D8)
{
    mPosition = gZeroCoord3;
    mRotation = 0.0f;
}

// Registers a marker's position and heading for stadium placement.
void cLocationObject::Register()
{
    SetTag("mrk");
    AddFloat("X", &mPosition.x, "-10000,10000,.1", 0);
    AddFloat("Y", &mPosition.y, "-10000,10000,.1", 0);
    AddFloat("Z", &mPosition.z, "-10000,10000,.1", 0);
    AddLabel("GetXYZFromCamera", "X#Y#Z");
    AddLabel("SetCameraXYZ", "X#Y#Z");
    AddFloat("Rotation", &mRotation, "-360,360,.1", 0);
    AddLabel("GetDebugPlayerRot", "Rotation");
    AddLabel("SetDebugPlayerRot", "Rotation");
}

// Allocates a new position record from the game heap.
cTunables* cLocationObject::Create()
{
    return new (gMainHeap) cLocationObject;
}

// Looks up a named marker for stadium placement.
cLocationObject* cLocationObject::Find(unsigned int nameHash)
{
    return (cLocationObject*)cTunablesList::Get()->Find(0x149EF3D8, nameHash, 0);
}

// Names the position record for the tuning system.
const char* cLocationObject::GetName()
{
    return lbl_8061BE10;
}

// Identifies the record type used for stadium marker lookups.
unsigned int cLocationObject::GetTypeId()
{
    return 0x149EF3D8;
}
