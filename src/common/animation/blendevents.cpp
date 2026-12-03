// Blend, slide, base-contact and direction markers identified by their retail tuning names.
// Their original source paths inside the animation unity object are unknown.
#include "common/animation/blendevents.h"

// Registers the first blend point under its class hash.
cBlend1::cBlend1() : cAnimationMarker(TYPE_ID)
{
}

// Creates a first blend marker on the game's main heap.
cTunables* cBlend1::Create()
{
    return new (gMainHeap) cBlend1;
}

// Registers the second blend point under its class hash.
cBlend2::cBlend2() : cAnimationMarker(TYPE_ID)
{
}

// Creates a second blend marker on the game's main heap.
cTunables* cBlend2::Create()
{
    return new (gMainHeap) cBlend2;
}

// Registers the third blend point under its class hash.
cBlend3::cBlend3() : cAnimationMarker(TYPE_ID)
{
}

// Creates a third blend marker on the game's main heap.
cTunables* cBlend3::Create()
{
    return new (gMainHeap) cBlend3;
}

// Registers the slide marker under its class hash.
cSlide::cSlide() : cAnimationMarker(TYPE_ID)
{
}

// Creates a slide marker on the game's main heap.
cTunables* cSlide::Create()
{
    return new (gMainHeap) cSlide;
}

// Registers the named marker with the animation tuning system.
cFirstTouchBase::cFirstTouchBase() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cFirstTouchBase::Create()
{
    return new (gMainHeap) cFirstTouchBase;
}

// Starts the left marker with neutral speed and lean.
cLeft::cLeft() : cAnimationMarker(TYPE_ID), mPlayerSpeed(0.0f), mPlayerLeaning(0.0f)
{
}

// Creates the marker on the game's main heap.
cTunables* cLeft::Create()
{
    return new (gMainHeap) cLeft;
}

// Exposes the speed and lean used by this direction marker.
void cLeft::Register()
{
    AddFloat("PlayerSpeed", &mPlayerSpeed, "0,4,.1", lbl_805DBD58);
    AddFloat("PlayerLeaning", &mPlayerLeaning, "-5,5,.1", lbl_805DBD58);
}

// Starts the right marker with neutral speed and lean.
cRight::cRight() : cAnimationMarker(TYPE_ID), mPlayerSpeed(0.0f), mPlayerLeaning(0.0f)
{
}

// Creates the marker on the game's main heap.
cTunables* cRight::Create()
{
    return new (gMainHeap) cRight;
}

// Exposes the speed and lean used by this direction marker.
void cRight::Register()
{
    AddFloat("PlayerSpeed", &mPlayerSpeed, "0,4,.1", lbl_805DBD58);
    AddFloat("PlayerLeaning", &mPlayerLeaning, "-5,5,.1", lbl_805DBD58);
}

// Registers the named marker with the animation tuning system.
cFacialAnim::cFacialAnim() : cAnimationMarker(TYPE_ID), mAnimState(0)
{
}

// Creates the marker on the game's main heap.
cTunables* cFacialAnim::Create()
{
    return new (gMainHeap) cFacialAnim;
}

// Registers the animation state selected by this marker.
void cFacialAnim::Register()
{
    AddHash("AnimState", &mAnimState);
}

// Passes the selected animation state to the event listeners.
void cFacialAnim::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, mAnimState, listener);
}
