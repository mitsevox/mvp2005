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

// Registers the named marker with the animation tuning system.
cSwitchBallHand::cSwitchBallHand() : cAnimationMarker(TYPE_ID), mDurationSeconds(1.0f)
{
}

// Creates the marker on the game's main heap.
cTunables* cSwitchBallHand::Create()
{
    return new (gMainHeap) cSwitchBallHand;
}

// Exposes the hand switch duration in seconds to the animation tuning data.
void cSwitchBallHand::Register()
{
    AddFloat("DurationSeconds", &mDurationSeconds, "0,10,.01", "1");
}

// Registers the named marker with the animation tuning system.
cNoPlayerCollisions::cNoPlayerCollisions() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cNoPlayerCollisions::Create()
{
    return new (gMainHeap) cNoPlayerCollisions;
}

// Sends twice the whole-unit duration to the event listeners.
void cNoPlayerCollisions::Dispatch(cWarpObject* target, cLibNode* listener, float, float duration)
{
    fn_8037893C(target, MARKER_KIND, this, (int)duration * 2, listener);
}

// Registers the named marker with the animation tuning system.
cLooseBall::cLooseBall() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cLooseBall::Create()
{
    return new (gMainHeap) cLooseBall;
}

// Sends twice the whole-unit duration to the event listeners.
void cLooseBall::Dispatch(cWarpObject* target, cLibNode* listener, float, float duration)
{
    fn_8037893C(target, MARKER_KIND, this, (int)duration * 2, listener);
}

// Registers the named marker with the animation tuning system.
cLaunchTwoManMove::cLaunchTwoManMove() : cAnimationMarker(TYPE_ID), mAnimState(0)
{
}

// Creates the marker on the game's main heap.
cTunables* cLaunchTwoManMove::Create()
{
    return new (gMainHeap) cLaunchTwoManMove;
}

// Registers the animation state selected by this marker.
void cLaunchTwoManMove::Register()
{
    AddHash("AnimState", &mAnimState);
}

// Passes the selected animation state to the event listeners.
void cLaunchTwoManMove::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, mAnimState, listener);
}

extern const char lbl_805DE84C[];
extern const char lbl_805DE858[];

// Registers the audio trigger with the shared tuning system.
cAudioTrigger::cAudioTrigger() : cAnimationMarker(TYPE_ID)
{
}

// Creates the audio marker on the main heap.
cTunables* cAudioTrigger::Create()
{
    return new (gMainHeap) cAudioTrigger;
}

// Exposes the trigger type as a choice from the existing audio names.
void cAudioTrigger::Register()
{
    AddEnum(lbl_805DE84C, &mTriggerType, lbl_805DE858, 0);
}

// Notifies listeners with the audio trigger record as the payload.
void cAudioTrigger::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, 0, listener);
}

extern const char lbl_805DE904[];
extern const char lbl_805DC180[];
extern const char lbl_805DC07C[];

// Registers this marker's type with the animation tuning system.
cChangeActionState::cChangeActionState() : cAnimationMarker(lbl_8068D5E0), mActionState(1)
{
}

// Creates this marker on the main heap.
cTunables* cChangeActionState::Create()
{
    return new (gMainHeap) cChangeActionState;
}

// Exposes the action state to assign when this marker is dispatched.
void cChangeActionState::Register()
{
    AddEnum(lbl_805DE904, &mActionState, lbl_805DC180, 0);
}

// Sends the selected action state as the notification's value.
void cChangeActionState::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, mActionState, listener);
}

// Supplies the name used to identify the tuning record.
const char* cChangeActionState::ClassName()
{
    return "cChangeActionState";
}

// Registers this marker's type with the animation tuning system.
cCollisionSyncPoint::cCollisionSyncPoint() : cAnimationMarker(TYPE_ID)
{
}

// Creates this marker on the main heap.
cTunables* cCollisionSyncPoint::Create()
{
    return new (gMainHeap) cCollisionSyncPoint;
}

// Supplies the name used to identify the tuning record.
const char* cCollisionSyncPoint::ClassName()
{
    return lbl_805DC07C;
}

// Registers this marker's type with the animation tuning system.
cBeginWarp::cBeginWarp() : cAnimationMarker(lbl_8068D5C4)
{
}

// Creates this marker on the main heap.
cTunables* cBeginWarp::Create()
{
    return new (gMainHeap) cBeginWarp;
}

// Supplies the name used to identify the tuning record.
const char* cBeginWarp::ClassName()
{
    return "cBeginWarp";
}
