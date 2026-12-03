// Leave events identify the action that can follow an animation. Retail name and type
// queries place these four constructors and factories at 0x802A97C0 through 0x802A998C
// and their inline methods at 0x802AC578 through 0x802AC6B4. The warp end, ball drop
// and late entry use the same marker interface. Their placement here is provisional,
// as are the source path and extent within animation_all.
#include "common/animation/exitevents.h"

// Registers the standing exit's type with the tuning system.
cLeaveToStand::cLeaveToStand() : cAnimationMarker(TYPE_ID) {
}

// Creates the standing exit record on the main heap.
cTunables* cLeaveToStand::Create() {
    return new (gMainHeap) cLeaveToStand;
}

// Registers the running exit's type with the tuning system.
cLeaveToRun::cLeaveToRun() : cAnimationMarker(TYPE_ID) {
}

// Creates the running exit record on the main heap.
cTunables* cLeaveToRun::Create() {
    return new (gMainHeap) cLeaveToRun;
}

// Registers the throwing exit's type with the tuning system.
cLeaveToThrow::cLeaveToThrow() : cAnimationMarker(TYPE_ID) {
}

// Creates the throwing exit record on the main heap.
cTunables* cLeaveToThrow::Create() {
    return new (gMainHeap) cLeaveToThrow;
}

// Registers the tagging exit's type with the tuning system.
cLeaveToTag::cLeaveToTag() : cAnimationMarker(TYPE_ID) {
}

// Creates the tagging exit record on the main heap.
cTunables* cLeaveToTag::Create() {
    return new (gMainHeap) cLeaveToTag;
}

// Registers the named marker with the animation tuning system.
cEndWarp::cEndWarp() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cEndWarp::Create()
{
    return new (gMainHeap) cEndWarp;
}

// Registers the named marker with the animation tuning system.
cDropBall::cDropBall() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cDropBall::Create()
{
    return new (gMainHeap) cDropBall;
}

// Registers the named marker with the animation tuning system.
cEnterLate::cEnterLate() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cEnterLate::Create()
{
    return new (gMainHeap) cEnterLate;
}
