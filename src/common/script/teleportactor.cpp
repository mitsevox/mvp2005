#include "common/script/teleportactor.h"

#include "common/ai/general/locationobject.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/sceneobject.h"
#include "common/script/scriptcommandcontext.h"

// Starts with no marker, no animation reset and zero heading.
cTeleportActor::cTeleportActor() : cScriptCommand(TYPE_ID)
{
    mMarker = 0;
    mUseMarker = false;
    mRotation = gZeroCoord3;
    mForceFlushAnimGoals = false;
}

// Registers the destination details and the option to clear animation goals.
void cTeleportActor::Register()
{
    BeginGroup("SetLocations");
    AddHash("Marker", &mMarker, "cLocationObject");
    AddBool("UseMarker", &mUseMarker, 0, 0);
    EndGroup("SetLocations");
    AddFloat("X", &mDestination.x, "-10000,10000,.1", 0);
    AddFloat("Y", &mDestination.y, "-10000,10000,.1", 0);
    AddFloat("Z", &mDestination.z, "-10000,10000,.1", 0);
    AddLabel("GetXYZFromCamera", "X#Y#Z");
    AddLabel("SetCameraXYZ", "X#Y#Z");
    AddFloat("Rotation", &mRotation.y, "-360,360,.1", 0);
    AddLabel("GetDebugPlayerRot", "Rotation");
    AddLabel("SetDebugPlayerRot", "Rotation");
    AddBool("ForceFlushAnimGoals", &mForceFlushAnimGoals, "", "0");
    AddString("ScriptInfo", 0, 0, "UseMarker,Marker,SetHeading");
}

// Teleport positions and heading need no preparation when their settings are applied.
void cTeleportActor::OnLoaded(unsigned int nameHash)
{
}

// Puts the actor on this track at the coordinates, or at an offset from the named marker.
void cTeleportActor::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        if (mForceFlushAnimGoals)
            player->SetActions(0, 0);
        if (mUseMarker) {
            cLocationObject* marker = cLocationObject::Find(mMarker);
            if (!marker) {
                PlacePlayer(player, gZeroCoord3, 0);
            } else {
                COORD3 position = marker->GetPosition();
                AddTo(position, mDestination);
                float heading = DEG_TO_RAD(marker->mRotation);
                PlacePlayer(player, position, &heading);
            }
        } else {
            float heading = DEG_TO_RAD(mRotation.y);
            PlacePlayer(player, mDestination, &heading);
        }
    }
}

// Allocates a teleport command from the game heap.
cTunables* cTeleportActor::Create()
{
    return new (cMemHeap::sMain) cTeleportActor;
}
