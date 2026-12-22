// The swing marker names come from the retail tuning records. The inner source
// path remains provisional within the animation unity object.
#include "common/animation/animationmarkers.h"

// Registers the contact-phase marker with the tuning system.
cSwingContactPhase::cSwingContactPhase() : cAnimationMarker(TYPE_ID) {
}

// Allocates a contact-phase marker on the game's main heap.
cTunables* cSwingContactPhase::Create() {
    return new (gMainHeap) cSwingContactPhase;
}

// Registers the mistimed non-contact marker with the tuning system.
cSwingMisTimedNonContactPhase::cSwingMisTimedNonContactPhase() : cAnimationMarker(TYPE_ID) {
}

// Allocates a mistimed non-contact marker on the game's main heap.
cTunables* cSwingMisTimedNonContactPhase::Create() {
    return new (gMainHeap) cSwingMisTimedNonContactPhase;
}

// Registers the sweet-spot marker with the tuning system.
cSwingSweetSpot::cSwingSweetSpot() : cAnimationMarker(TYPE_ID) {
}

// Allocates a sweet-spot marker on the game's main heap.
cTunables* cSwingSweetSpot::Create() {
    return new (gMainHeap) cSwingSweetSpot;
}

// Registers the strike-plane marker with the tuning system.
cSwingBreaksStrikePlane::cSwingBreaksStrikePlane() : cAnimationMarker(TYPE_ID) {
}

// Allocates a strike-plane marker on the game's main heap.
cTunables* cSwingBreaksStrikePlane::Create() {
    return new (gMainHeap) cSwingBreaksStrikePlane;
}

// Registers the named marker with the animation tuning system.
cStartSwing::cStartSwing() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cStartSwing::Create()
{
    return new (gMainHeap) cStartSwing;
}

// Registers the named marker with the animation tuning system.
cEndCheckSwing::cEndCheckSwing() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cEndCheckSwing::Create()
{
    return new (gMainHeap) cEndCheckSwing;
}

// Sends the end-of-check-swing marker without an extra event value.
void cEndCheckSwing::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, 0, listener);
}

// Registers the named marker with the animation tuning system.
cHitByPitch::cHitByPitch() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cHitByPitch::Create()
{
    return new (gMainHeap) cHitByPitch;
}

// Exposes where the pitch hit the batter as a tunable choice.
void cHitByPitch::Register()
{
    AddInt("hitwhere", &mHitWhere, "0,1", 0);
}

// Registers this marker's type with the animation tuning system.
cSwingComplete::cSwingComplete() : cAnimationMarker(TYPE_ID)
{
}

// Creates this marker on the main heap.
cTunables* cSwingComplete::Create()
{
    return new (gMainHeap) cSwingComplete;
}

// This marker has no tunable settings.
void cEndCheckSwing::Register()
{
}
