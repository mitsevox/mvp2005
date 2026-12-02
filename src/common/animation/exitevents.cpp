// Leave events identify the action that can follow an animation. Retail name and type
// queries place these four constructors and factories at 0x802A97C0 through 0x802A998C
// and their inline methods at 0x802AC578 through 0x802AC6B4. The source path and
// extent within animation_all are provisional.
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
