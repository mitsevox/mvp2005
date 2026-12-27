// animationmarkers.cpp: the marker classes an animation's event list can name (animationmarkers.h).
// Its code runs from cReleaseBall's constructor to cCollisionSyncPoint::Create
// (0x802A79BC..0x802A9B68); the small virtual methods follow at the end of the object. The file and
// its name are ours (evidence.tsv).
#include "common/animation/animationmarkers.h"

// Registers this marker under its class ID and constructs the inherited transform.
cReleaseBall::cReleaseBall() : cAnimationTransformMarker(TYPE_ID)
{
}

// Exposes the throw speed and difficulty to the tuning registry.
void cReleaseBall::Register()
{
    AddEnum("ThrowDifficulty", &mThrowDifficulty, "Routine,Easy,Medium,Hard,Extreme", 0);
    AddFloat("ThrowSpeedMPH", &mThrowSpeedMPH, "0,120,0", "65");
}

// Creates a marker on the main heap.
cTunables* cReleaseBall::Create()
{
    return new (cMemHeap::sMain) cReleaseBall;
}

// Registers the contact-phase marker with the tuning system.
cSwingContactPhase::cSwingContactPhase() : cAnimationMarker(TYPE_ID) {
}

// Allocates a contact-phase marker on the game's main heap.
cTunables* cSwingContactPhase::Create() {
    return new (cMemHeap::sMain) cSwingContactPhase;
}

// Registers the mistimed non-contact marker with the tuning system.
cSwingMisTimedNonContactPhase::cSwingMisTimedNonContactPhase() : cAnimationMarker(TYPE_ID) {
}

// Allocates a mistimed non-contact marker on the game's main heap.
cTunables* cSwingMisTimedNonContactPhase::Create() {
    return new (cMemHeap::sMain) cSwingMisTimedNonContactPhase;
}

// Registers the sweet-spot marker with the tuning system.
cSwingSweetSpot::cSwingSweetSpot() : cAnimationMarker(TYPE_ID) {
}

// Allocates a sweet-spot marker on the game's main heap.
cTunables* cSwingSweetSpot::Create() {
    return new (cMemHeap::sMain) cSwingSweetSpot;
}

// Registers the strike-plane marker with the tuning system.
cSwingBreaksStrikePlane::cSwingBreaksStrikePlane() : cAnimationMarker(TYPE_ID) {
}

// Allocates a strike-plane marker on the game's main heap.
cTunables* cSwingBreaksStrikePlane::Create() {
    return new (cMemHeap::sMain) cSwingBreaksStrikePlane;
}

// Registers this marker's type with the animation tuning system.
cSwingComplete::cSwingComplete() : cAnimationMarker(TYPE_ID)
{
}

// Creates this marker on the main heap.
cTunables* cSwingComplete::Create()
{
    return new (cMemHeap::sMain) cSwingComplete;
}

// Registers this marker under its class ID and constructs the inherited transform.
cCatchBall::cCatchBall() : cAnimationTransformMarker(TYPE_ID), mUseDuration(false)
{
}

// Exposes the catch style, hand, positioning, and timing inputs.
void cCatchBall::Register()
{
    AddEnum("Type_StJmpDvClmb", &mCatchType,
            "?,Jump,Dive,Climb,Stand,StandStretch,Run,RunStretch,Slide,ComebackerStand", "Stand");
    AddEnum("Difficulty", &mDifficulty, "Routine,Easy,Medium,Hard,Extreme", "Easy");
    AddFloat("Direction", &mDirection, "-180,180", "0");
    AddFloat("CatchSpread", &mCatchSpread, "0,360", "180");
    AddBool("Juggle", &mJuggle, "0,1", "0");
    AddBool("BackHand", &mBackHand, "0,1", "0");
    AddBool("BareHand", &mBareHand, "0,1", "0");
    AddBool("OverShoulder", &mOverShoulder, "0,1", "0");
    AddBool("UseDuration", &mUseDuration, 0, "0");
    AddBool("Drop", &mDrop, "0,1", "0");
}

// Creates a marker on the main heap.
cTunables* cCatchBall::Create()
{
    return new (cMemHeap::sMain) cCatchBall;
}

// Records the duration when requested and delivers the event.
void cCatchBall::Dispatch(cWarpObject* source, cLibNode* listener, float time, float duration)
{
    if (mUseDuration) {
        mDuration = duration;
    }
    cAnimationEvent::Dispatch(source, listener, time, duration);
}

// Registers this marker under its class ID and constructs the inherited transform.
cTouchBase::cTouchBase() : cAnimationTransformMarker(TYPE_ID)
{
}

// Exposes the contact limb as an enumerated setting.
void cTouchBase::Register()
{
    AddEnum("Limb_RfLfRhLh", &mLimb, "RightFoot,LeftFoot,RightHand,LeftHand,RootBone", 0);
}

// Selects the limb for the playback transform.
int cTouchBase::GetTransformLimb()
{
    signed char limb;
    switch (mLimb) {
    default:
    case 0:
        limb = cSkeletonNodes::sRFoot;
        break;
    case 1:
        limb = cSkeletonNodes::sLFoot;
        break;
    case 2:
        limb = cSkeletonNodes::sRHand;
        break;
    case 3:
        limb = cSkeletonNodes::sLHand;
        break;
    case 4:
        limb = cSkeletonNodes::sHips;
        break;
    }
    return limb;
}

// Creates a marker on the main heap.
cTunables* cTouchBase::Create()
{
    return new (cMemHeap::sMain) cTouchBase;
}

// Registers the named marker with the animation tuning system.
cFirstTouchBase::cFirstTouchBase() : cAnimationMarker(TYPE_ID)
{
}

// This marker has no tunable settings.
void cFirstTouchBase::Register()
{
}

// Creates the marker on the game's main heap.
cTunables* cFirstTouchBase::Create()
{
    return new (cMemHeap::sMain) cFirstTouchBase;
}

// Exposes the direction and spread allowed for the tag.
void cTagRunner::Register()
{
    AddInt("TagDirection", &mTagDirection, "-180,180", "0");
    AddInt("TagSpread", &mTagSpread, "0,360", "180");
}

// Registers this marker under its class ID and constructs the inherited transform.
cTagRunner::cTagRunner() : cAnimationTransformMarker(TYPE_ID)
{
}

// Creates a marker on the main heap.
cTunables* cTagRunner::Create()
{
    return new (cMemHeap::sMain) cTagRunner;
}

// Registers the first blend point under its class hash.
cBlend1::cBlend1() : cAnimationMarker(TYPE_ID)
{
}

// Creates a first blend marker on the game's main heap.
cTunables* cBlend1::Create()
{
    return new (cMemHeap::sMain) cBlend1;
}

// Registers the second blend point under its class hash.
cBlend2::cBlend2() : cAnimationMarker(TYPE_ID)
{
}

// Creates a second blend marker on the game's main heap.
cTunables* cBlend2::Create()
{
    return new (cMemHeap::sMain) cBlend2;
}

// Registers the third blend point under its class hash.
cBlend3::cBlend3() : cAnimationMarker(TYPE_ID)
{
}

// Creates a third blend marker on the game's main heap.
cTunables* cBlend3::Create()
{
    return new (cMemHeap::sMain) cBlend3;
}

// Starts the left marker with neutral speed and lean.
cLeft::cLeft() : cAnimationMarker(TYPE_ID), mPlayerSpeed(0.0f), mPlayerLeaning(0.0f)
{
}

// Exposes the speed and lean used by this direction marker.
void cLeft::Register()
{
    AddFloat("PlayerSpeed", &mPlayerSpeed, "0,4,.1", "0");
    AddFloat("PlayerLeaning", &mPlayerLeaning, "-5,5,.1", "0");
}

// Creates the marker on the game's main heap.
cTunables* cLeft::Create()
{
    return new (cMemHeap::sMain) cLeft;
}

// Registers the slide marker under its class hash.
cSlide::cSlide() : cAnimationMarker(TYPE_ID)
{
}

// Creates a slide marker on the game's main heap.
cTunables* cSlide::Create()
{
    return new (cMemHeap::sMain) cSlide;
}

// Registers this marker's type with the animation tuning system.
cDirtEvent::cDirtEvent() : cAnimationMarker(TYPE_ID)
{
    mLeftButt = false;
    mRightButt = false;
    mLeftQuad = false;
    mRightQuad = false;
    mLeftShin = false;
    mRightShin = false;
    mChest = false;
    mFrontLeftRip = false;
    mFrontRightRip = false;
    mBackLeftRip = false;
    mBackRightRip = false;
}

// Lets the tuning data select any of the recorded dirt locations.
void cDirtEvent::Register()
{
    BeginGroup("Dirt_Locations");
    AddBool("Left_Butt", &mLeftButt, 0, "0");
    AddBool("Right_Butt", &mRightButt, 0, "0");
    AddBool("Left_Quad", &mLeftQuad, 0, "0");
    AddBool("Right_Quad", &mRightQuad, 0, "0");
    AddBool("Left_Shin", &mLeftShin, 0, "0");
    AddBool("Right_Shin", &mRightShin, 0, "0");
    AddBool("Chest", &mChest, 0, "0");
    AddBool("Front_Left_Rip", &mFrontLeftRip, 0, "0");
    AddBool("Front_Right_Rip", &mFrontRightRip, 0, "0");
    AddBool("Back_Left_Rip", &mBackLeftRip, 0, "0");
    AddBool("Back_Right_Rip", &mBackRightRip, 0, "0");
    EndGroup("Dirt_Locations");
}

// Creates this marker on the main heap.
cTunables* cDirtEvent::Create()
{
    return new (cMemHeap::sMain) cDirtEvent;
}

// Registers this marker's type with the animation tuning system.
cSpectacularAnimation::cSpectacularAnimation() : cAnimationMarker(TYPE_ID)
{
}

// This marker has no tunable settings.
void cSpectacularAnimation::Register()
{
}

// Creates this marker on the main heap.
cTunables* cSpectacularAnimation::Create()
{
    return new (cMemHeap::sMain) cSpectacularAnimation;
}

// Registers this marker's type with the animation tuning system.
cSignatureHRToFirstCelebration::cSignatureHRToFirstCelebration() : cAnimationMarker(TYPE_ID)
{
}

// This marker has no tunable settings.
void cSignatureHRToFirstCelebration::Register()
{
}

// Creates this marker on the main heap.
cTunables* cSignatureHRToFirstCelebration::Create()
{
    return new (cMemHeap::sMain) cSignatureHRToFirstCelebration;
}

// Registers this marker under its class ID and constructs the inherited transform.
cAccessorize::cAccessorize() : cAnimationTransformMarker(TYPE_ID), mBatInHand(false)
{
}

// Lets the marker specify whether a bat is held.
void cAccessorize::Register()
{
    AddBool("BatInHand", &mBatInHand, 0, 0);
}

// Creates a marker on the main heap.
cTunables* cAccessorize::Create()
{
    return new (cMemHeap::sMain) cAccessorize;
}

// Starts the right marker with neutral speed and lean.
cRight::cRight() : cAnimationMarker(TYPE_ID), mPlayerSpeed(0.0f), mPlayerLeaning(0.0f)
{
}

// Exposes the speed and lean used by this direction marker.
void cRight::Register()
{
    AddFloat("PlayerSpeed", &mPlayerSpeed, "0,4,.1", "0");
    AddFloat("PlayerLeaning", &mPlayerLeaning, "-5,5,.1", "0");
}

// Creates the marker on the game's main heap.
cTunables* cRight::Create()
{
    return new (cMemHeap::sMain) cRight;
}

// Registers the named marker with the animation tuning system.
cHitByPitch::cHitByPitch() : cAnimationMarker(TYPE_ID)
{
}

// Exposes where the pitch hit the batter as a tunable choice.
void cHitByPitch::Register()
{
    AddInt("hitwhere", &mHitWhere, "0,1", 0);
}

// Creates the marker on the game's main heap.
cTunables* cHitByPitch::Create()
{
    return new (cMemHeap::sMain) cHitByPitch;
}

// Registers the named marker with the animation tuning system.
cStartSwing::cStartSwing() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cStartSwing::Create()
{
    return new (cMemHeap::sMain) cStartSwing;
}

unsigned int cEndSlide::sTypeId = HashString(ClassName(), 0);

// Registers this marker's type with the animation tuning system.
cEndSlide::cEndSlide() : cAnimationMarker(sTypeId)
{
}

// Creates this marker on the main heap.
cTunables* cEndSlide::Create()
{
    return new (cMemHeap::sMain) cEndSlide;
}

// Registers the named marker with the animation tuning system.
cEndWarp::cEndWarp() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cEndWarp::Create()
{
    return new (cMemHeap::sMain) cEndWarp;
}

unsigned int cBeginWarp::sTypeId = HashString(ClassName(), 0);

// Registers this marker's type with the animation tuning system.
cBeginWarp::cBeginWarp() : cAnimationMarker(sTypeId)
{
}

// Creates this marker on the main heap.
cTunables* cBeginWarp::Create()
{
    return new (cMemHeap::sMain) cBeginWarp;
}

// Registers the named marker with the animation tuning system.
cFacialAnim::cFacialAnim() : cAnimationMarker(TYPE_ID), mAnimState(0)
{
}

// Registers the animation state selected by this marker.
void cFacialAnim::Register()
{
    AddHash("AnimState", &mAnimState);
}

// Passes the selected animation state to the event listeners.
void cFacialAnim::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, mAnimState, listener);
}

// Creates the marker on the game's main heap.
cTunables* cFacialAnim::Create()
{
    return new (cMemHeap::sMain) cFacialAnim;
}

// The settings that stand for no hand animation.
static const unsigned int kZeroName = HashString("0", 0);
static const unsigned int kNoneName = HashString("none", 0);

// Starts with no selected hand animation.
cHandAnim::cHandAnim() : cAnimationMarker(TYPE_ID), mAnimState(0)
{
}

// Exposes the hand state supplied to the event listeners.
void cHandAnim::Register()
{
    AddHash("AnimState", &mAnimState);
}

// Supplies the fallback state for an empty setting and clears the two reserved choices.
void cHandAnim::OnLoaded(unsigned int nameHash)
{
    if (mAnimState == 0) {
        mAnimState = DEFAULT_ANIMATION;
    } else if (mAnimState == kZeroName || mAnimState == kNoneName) {
        mAnimState = 0;
    }
}

// Creates the hand marker on the main heap.
cTunables* cHandAnim::Create()
{
    return new (cMemHeap::sMain) cHandAnim;
}

// Sends the hand animation state to the event listeners.
void cHandAnim::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, mAnimState, listener);
}

unsigned int cHandAnimIdle::sTypeId = HashString(ClassName(), 0);

// Registers the marker with its runtime tuning type.
cHandAnimIdle::cHandAnimIdle() : cAnimationMarker(sTypeId)
{
}

// Allocates the marker on the main heap.
cTunables* cHandAnimIdle::Create()
{
    return new (cMemHeap::sMain) cHandAnimIdle;
}

// Sends the marker without an extra numeric value.
void cHandAnimIdle::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, 0, listener);
}

unsigned int cHandAnimClosed::sTypeId = HashString(ClassName(), 0);

// Registers the marker with its runtime tuning type.
cHandAnimClosed::cHandAnimClosed() : cAnimationMarker(sTypeId)
{
}

// Allocates the marker on the main heap.
cTunables* cHandAnimClosed::Create()
{
    return new (cMemHeap::sMain) cHandAnimClosed;
}

// Sends the marker without an extra numeric value.
void cHandAnimClosed::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, 0, listener);
}

unsigned int cHandAnimHoldBall::sTypeId = HashString(ClassName(), 0);

// Registers the marker with its runtime tuning type.
cHandAnimHoldBall::cHandAnimHoldBall() : cAnimationMarker(sTypeId)
{
}

// Allocates the marker on the main heap.
cTunables* cHandAnimHoldBall::Create()
{
    return new (cMemHeap::sMain) cHandAnimHoldBall;
}

// Sends the marker without an extra numeric value.
void cHandAnimHoldBall::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, 0, listener);
}

unsigned int cHeadTracking::sTypeId = HashString(ClassName(), 0);

// Registers the marker with its runtime tuning type.
cHeadTracking::cHeadTracking() : cAnimationMarker(sTypeId),
      mHeadTracking(true), mDurationSeconds(1.0f), mSecondsToTurn(1.0f)
{
}

// Exposes the enable switch, duration and time to turn.
void cHeadTracking::Register()
{
    AddBool("HeadTrackingOnOff", &mHeadTracking, "", "1");
    AddFloat("DurationSeconds", &mDurationSeconds, "0,10,.01", "1");
    AddFloat("SecondsToTurn", &mSecondsToTurn, "0,2,.01", "1");
}

// Allocates the marker on the main heap.
cTunables* cHeadTracking::Create()
{
    return new (cMemHeap::sMain) cHeadTracking;
}

// Sends the marker without an extra numeric value.
void cHeadTracking::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, 0, listener);
}

// Registers the hat marker with the normal notification selected initially.
cHatAnim::cHatAnim() : cAnimationMarker(TYPE_ID), mLaunchHat(false)
{
}

// Exposes whether the marker sends the launch notification.
void cHatAnim::Register()
{
    AddBool("LaunchHat", &mLaunchHat, "", "0");
}

// Creates the hat marker on the main heap.
cTunables* cHatAnim::Create()
{
    return new (cMemHeap::sMain) cHatAnim;
}

// Sends the chosen notification with twice the whole-unit duration.
void cHatAnim::Dispatch(cWarpObject* target, cLibNode* listener, float, float duration)
{
    if (!mLaunchHat)
        RaiseEvent(target, MARKER_KIND, this, (int)duration * 2, listener);
    else
        RaiseEvent(target, LAUNCH_MARKER_KIND, this, (int)duration * 2, listener);
}

// Registers the named marker with the animation tuning system.
cSwitchBallHand::cSwitchBallHand() : cAnimationMarker(TYPE_ID), mDurationSeconds(1.0f)
{
}

// Exposes the hand switch duration in seconds to the animation tuning data.
void cSwitchBallHand::Register()
{
    AddFloat("DurationSeconds", &mDurationSeconds, "0,10,.01", "1");
}

// Creates the marker on the game's main heap.
cTunables* cSwitchBallHand::Create()
{
    return new (cMemHeap::sMain) cSwitchBallHand;
}

// Registers the named marker with the animation tuning system.
cEndCheckSwing::cEndCheckSwing() : cAnimationMarker(TYPE_ID)
{
}

// This marker has no tunable settings.
void cEndCheckSwing::Register()
{
}

// Sends the end-of-check-swing marker without an extra event value.
void cEndCheckSwing::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, 0, listener);
}

// Creates the marker on the game's main heap.
cTunables* cEndCheckSwing::Create()
{
    return new (cMemHeap::sMain) cEndCheckSwing;
}

// Registers the audio trigger with the shared tuning system.
cAudioTrigger::cAudioTrigger() : cAnimationMarker(TYPE_ID)
{
}

// Exposes the trigger type as a choice from the existing audio names.
void cAudioTrigger::Register()
{
    AddEnum("TriggerType", &mTriggerType,
            "UmpireSafe,UmpireSafeClose,UmpireOut,UmpireOutClose,UmpireStrikeLooking,"
            "Umpire3rdStrikeLooking,UmpireBall,UmpireStrike,UmpireFoul,UmpireWalk,FielderCallBall,"
            "RelayCallBall", 0);
}

// Creates the audio marker on the main heap.
cTunables* cAudioTrigger::Create()
{
    return new (cMemHeap::sMain) cAudioTrigger;
}

// Notifies listeners with the audio trigger record as the payload.
void cAudioTrigger::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, 0, listener);
}

// Registers the named marker with the animation tuning system.
cLaunchTwoManMove::cLaunchTwoManMove() : cAnimationMarker(TYPE_ID), mAnimState(0)
{
}

// Creates the marker on the game's main heap.
cTunables* cLaunchTwoManMove::Create()
{
    return new (cMemHeap::sMain) cLaunchTwoManMove;
}

// Registers the animation state selected by this marker.
void cLaunchTwoManMove::Register()
{
    AddHash("AnimState", &mAnimState);
}

// Passes the selected animation state to the event listeners.
void cLaunchTwoManMove::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, mAnimState, listener);
}

// Registers the named marker with the animation tuning system.
cDropBall::cDropBall() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cDropBall::Create()
{
    return new (cMemHeap::sMain) cDropBall;
}

// Registers the named marker with the animation tuning system.
cNoPlayerCollisions::cNoPlayerCollisions() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cNoPlayerCollisions::Create()
{
    return new (cMemHeap::sMain) cNoPlayerCollisions;
}

// Sends twice the whole-unit duration to the event listeners.
void cNoPlayerCollisions::Dispatch(cWarpObject* target, cLibNode* listener, float, float duration)
{
    RaiseEvent(target, MARKER_KIND, this, (int)duration * 2, listener);
}

// Registers the named marker with the animation tuning system.
cLooseBall::cLooseBall() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cLooseBall::Create()
{
    return new (cMemHeap::sMain) cLooseBall;
}

// Sends twice the whole-unit duration to the event listeners.
void cLooseBall::Dispatch(cWarpObject* target, cLibNode* listener, float, float duration)
{
    RaiseEvent(target, MARKER_KIND, this, (int)duration * 2, listener);
}

// Registers the standing exit's type with the tuning system.
cLeaveToStand::cLeaveToStand() : cAnimationMarker(TYPE_ID) {
}

// Creates the standing exit record on the main heap.
cTunables* cLeaveToStand::Create() {
    return new (cMemHeap::sMain) cLeaveToStand;
}

// Registers the running exit's type with the tuning system.
cLeaveToRun::cLeaveToRun() : cAnimationMarker(TYPE_ID) {
}

// Creates the running exit record on the main heap.
cTunables* cLeaveToRun::Create() {
    return new (cMemHeap::sMain) cLeaveToRun;
}

// Registers the throwing exit's type with the tuning system.
cLeaveToThrow::cLeaveToThrow() : cAnimationMarker(TYPE_ID) {
}

// Creates the throwing exit record on the main heap.
cTunables* cLeaveToThrow::Create() {
    return new (cMemHeap::sMain) cLeaveToThrow;
}

// Registers the tagging exit's type with the tuning system.
cLeaveToTag::cLeaveToTag() : cAnimationMarker(TYPE_ID) {
}

// Creates the tagging exit record on the main heap.
cTunables* cLeaveToTag::Create() {
    return new (cMemHeap::sMain) cLeaveToTag;
}

// Registers the named marker with the animation tuning system.
cEnterLate::cEnterLate() : cAnimationMarker(TYPE_ID)
{
}

// Creates the marker on the game's main heap.
cTunables* cEnterLate::Create()
{
    return new (cMemHeap::sMain) cEnterLate;
}

unsigned int cChangeActionState::sTypeId = HashString(ClassName(), 0);

// Registers this marker's type with the animation tuning system.
cChangeActionState::cChangeActionState() : cAnimationMarker(sTypeId), mActionState(1)
{
}

// Creates this marker on the main heap.
cTunables* cChangeActionState::Create()
{
    return new (cMemHeap::sMain) cChangeActionState;
}

// Exposes the action state to assign when this marker is dispatched.
void cChangeActionState::Register()
{
    AddEnum("ActionState", &mActionState, ACTION_STATE_NAMES, 0);
}

// Sends the selected action state as the notification's value.
void cChangeActionState::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, MARKER_KIND, this, mActionState, listener);
}

// Registers this marker's type with the animation tuning system.
cCollisionSyncPoint::cCollisionSyncPoint() : cAnimationMarker(TYPE_ID)
{
}

// Creates this marker on the main heap.
cTunables* cCollisionSyncPoint::Create()
{
    return new (cMemHeap::sMain) cCollisionSyncPoint;
}
