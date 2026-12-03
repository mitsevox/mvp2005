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

extern const char lbl_805DE83C[];
extern const char lbl_805DBC10[];
extern unsigned int lbl_8068D5C8;
extern unsigned int lbl_8068D5CC;

// Registers the hat marker with the normal notification selected initially.
cHatAnim::cHatAnim() : cAnimationMarker(TYPE_ID), mLaunchHat(false)
{
}

// Creates the hat marker on the main heap.
cTunables* cHatAnim::Create()
{
    return new (gMainHeap) cHatAnim;
}

// Exposes whether the marker sends the launch notification.
void cHatAnim::Register()
{
    AddBool(lbl_805DE83C, &mLaunchHat, lbl_805DBC10, lbl_805DBD58);
}

// Sends the chosen notification with twice the whole-unit duration.
void cHatAnim::Dispatch(cWarpObject* target, cLibNode* listener, float, float duration)
{
    if (!mLaunchHat)
        fn_8037893C(target, MARKER_KIND, this, (int)duration * 2, listener);
    else
        fn_8037893C(target, LAUNCH_MARKER_KIND, this, (int)duration * 2, listener);
}

// Starts with no selected hand animation.
cHandAnim::cHandAnim() : cAnimationMarker(TYPE_ID), mAnimState(0)
{
}

// Creates the hand marker on the main heap.
cTunables* cHandAnim::Create()
{
    return new (gMainHeap) cHandAnim;
}

// Exposes the hand state supplied to the event listeners.
void cHandAnim::Register()
{
    AddHash("AnimState", &mAnimState);
}

// Supplies the fallback state for an empty setting and clears the two reserved choices.
void cHandAnim::Slot8()
{
    if (mAnimState == 0) {
        mAnimState = DEFAULT_ANIMATION;
    } else if (mAnimState == lbl_8068D5C8 || mAnimState == lbl_8068D5CC) {
        mAnimState = 0;
    }
}

// Sends the hand animation state to the event listeners.
void cHandAnim::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, mAnimState, listener);
}

// Registers the marker with its runtime tuning type.
cHandAnimIdle::cHandAnimIdle() : cAnimationMarker(lbl_8068D5D0)
{
}

// Allocates the marker on the main heap.
cTunables* cHandAnimIdle::Create()
{
    return new (gMainHeap) cHandAnimIdle;
}

// Sends the marker without an extra numeric value.
void cHandAnimIdle::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, 0, listener);
}

// Supplies the class name from the tuning data.
const char* cHandAnimIdle::ClassName()
{
    return "cHandAnimIdle";
}

// Registers the marker with its runtime tuning type.
cHandAnimClosed::cHandAnimClosed() : cAnimationMarker(lbl_8068D5D4)
{
}

// Allocates the marker on the main heap.
cTunables* cHandAnimClosed::Create()
{
    return new (gMainHeap) cHandAnimClosed;
}

// Sends the marker without an extra numeric value.
void cHandAnimClosed::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, 0, listener);
}

// Supplies the class name from the tuning data.
const char* cHandAnimClosed::ClassName()
{
    return "cHandAnimClosed";
}

// Registers the marker with its runtime tuning type.
cHandAnimHoldBall::cHandAnimHoldBall() : cAnimationMarker(lbl_8068D5D8)
{
}

// Allocates the marker on the main heap.
cTunables* cHandAnimHoldBall::Create()
{
    return new (gMainHeap) cHandAnimHoldBall;
}

// Sends the marker without an extra numeric value.
void cHandAnimHoldBall::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, 0, listener);
}

// Supplies the class name from the tuning data.
const char* cHandAnimHoldBall::ClassName()
{
    return "cHandAnimHoldBall";
}

// Registers the marker with its runtime tuning type.
cHeadTracking::cHeadTracking() : cAnimationMarker(lbl_8068D5DC),
      mHeadTracking(true), mDurationSeconds(1.0f), mSecondsToTurn(1.0f)
{
}

// Allocates the marker on the main heap.
cTunables* cHeadTracking::Create()
{
    return new (gMainHeap) cHeadTracking;
}

// Sends the marker without an extra numeric value.
void cHeadTracking::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, MARKER_KIND, this, 0, listener);
}

// Supplies the class name from the tuning data.
const char* cHeadTracking::ClassName()
{
    return "cHeadTracking";
}

extern const char lbl_805DE7F4[];
extern const char lbl_805DCD6C[];
extern const char lbl_805DE808[];
extern const char lbl_805DE818[];
extern const char lbl_805DE824[];
extern const char lbl_805DE834[];

// Exposes the enable switch, duration and time to turn.
void cHeadTracking::Register()
{
    AddBool(lbl_805DE7F4, &mHeadTracking, lbl_805DBC10, lbl_805DCD6C);
    AddFloat(lbl_805DE808, &mDurationSeconds, lbl_805DE818, lbl_805DCD6C);
    AddFloat(lbl_805DE824, &mSecondsToTurn, lbl_805DE834, lbl_805DCD6C);
}

// Registers this marker's type with the animation tuning system.
cEndSlide::cEndSlide() : cAnimationMarker(lbl_8068D5C0)
{
}

// Creates this marker on the main heap.
cTunables* cEndSlide::Create()
{
    return new (gMainHeap) cEndSlide;
}

// Supplies the name used to identify the tuning record.
const char* cEndSlide::ClassName()
{
    return "cEndSlide";
}

// Registers this marker's type with the animation tuning system.
cSpectacularAnimation::cSpectacularAnimation() : cAnimationMarker(TYPE_ID)
{
}

// Creates this marker on the main heap.
cTunables* cSpectacularAnimation::Create()
{
    return new (gMainHeap) cSpectacularAnimation;
}

// This marker has no tunable settings.
void cSpectacularAnimation::Register()
{
}

// Registers this marker's type with the animation tuning system.
cSignatureHRToFirstCelebration::cSignatureHRToFirstCelebration() : cAnimationMarker(TYPE_ID)
{
}

// Creates this marker on the main heap.
cTunables* cSignatureHRToFirstCelebration::Create()
{
    return new (gMainHeap) cSignatureHRToFirstCelebration;
}

// This marker has no tunable settings.
void cSignatureHRToFirstCelebration::Register()
{
}

extern const char lbl_805DE728[];
extern const char lbl_805DE738[];
extern const char lbl_805DE744[];
extern const char lbl_805DE750[];
extern const char lbl_805DE75C[];
extern const char lbl_805DE768[];
extern const char lbl_805DE774[];
extern const char lbl_805DE780[];
extern const char lbl_805DE788[];
extern const char lbl_805DE798[];
extern const char lbl_805DE7A8[];
extern const char lbl_805DE7B8[];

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

// Creates this marker on the main heap.
cTunables* cDirtEvent::Create()
{
    return new (gMainHeap) cDirtEvent;
}

// Lets the tuning data select any of the recorded dirt locations.
void cDirtEvent::Register()
{
    BeginGroup(lbl_805DE728);
    AddBool(lbl_805DE738, &mLeftButt, 0, lbl_805DBD58);
    AddBool(lbl_805DE744, &mRightButt, 0, lbl_805DBD58);
    AddBool(lbl_805DE750, &mLeftQuad, 0, lbl_805DBD58);
    AddBool(lbl_805DE75C, &mRightQuad, 0, lbl_805DBD58);
    AddBool(lbl_805DE768, &mLeftShin, 0, lbl_805DBD58);
    AddBool(lbl_805DE774, &mRightShin, 0, lbl_805DBD58);
    AddBool(lbl_805DE780, &mChest, 0, lbl_805DBD58);
    AddBool(lbl_805DE788, &mFrontLeftRip, 0, lbl_805DBD58);
    AddBool(lbl_805DE798, &mFrontRightRip, 0, lbl_805DBD58);
    AddBool(lbl_805DE7A8, &mBackLeftRip, 0, lbl_805DBD58);
    AddBool(lbl_805DE7B8, &mBackRightRip, 0, lbl_805DBD58);
    EndGroup(lbl_805DE728);
}

// This marker has no tunable settings.
void cFirstTouchBase::Register()
{
}

extern signed char lbl_806EF9C4, lbl_806EF9C5, lbl_806EF9C6, lbl_806EF9C7;
extern signed char lbl_806EF9C9, lbl_806EF9CA, lbl_806EF9CB;
extern const char lbl_805DE570[], lbl_805DE580[], lbl_805DE5A4[], lbl_805DE5B4[], lbl_805DE5BC[];
extern const char lbl_805DE5C0[], lbl_805DE5D4[], lbl_805DC6DC[], lbl_805DE620[], lbl_805DE62C[];
extern const char lbl_805DE158[], lbl_805DE634[], lbl_805DBD58[], lbl_805DE640[], lbl_805DE64C[];
extern const char lbl_805DE654[], lbl_805DE658[], lbl_805DCD3C[], lbl_805DE660[], lbl_805DE66C[];
extern const char lbl_805DE678[], lbl_805DE688[], lbl_805DE694[], lbl_805DE69C[], lbl_805DE6AC[];
extern const char lbl_805DE6DC[], lbl_805DE6EC[], lbl_805DE7C8[];

// Registers this marker under its class ID and constructs the inherited transform.
cReleaseBall::cReleaseBall() : cAnimationTransformMarker(TYPE_ID)
{
}

// Creates a marker on the main heap.
cTunables* cReleaseBall::Create()
{
    return new (gMainHeap) cReleaseBall;
}

// Exposes the throw speed and difficulty to the tuning registry.
void cReleaseBall::Register()
{
    AddEnum(lbl_805DE570, &mThrowDifficulty, lbl_805DE580, 0);
    AddFloat(lbl_805DE5A4, &mThrowSpeedMPH, lbl_805DE5B4, lbl_805DE5BC);
}

// Selects the limb for the playback transform.
int cReleaseBall::GetTransformLimb()
{
    return lbl_806EF9C5;
}

// Registers this marker under its class ID and constructs the inherited transform.
cCatchBall::cCatchBall() : cAnimationTransformMarker(TYPE_ID), mUseDuration(false)
{
}

// Creates a marker on the main heap.
cTunables* cCatchBall::Create()
{
    return new (gMainHeap) cCatchBall;
}

// Exposes the catch style, hand, positioning, and timing inputs.
void cCatchBall::Register()
{
    AddEnum(lbl_805DE5C0, &mCatchType, lbl_805DE5D4, lbl_805DC6DC);
    AddEnum(lbl_805DE620, &mDifficulty, lbl_805DE580, lbl_805DE62C);
    AddFloat(lbl_805DE158, &mDirection, lbl_805DE634, lbl_805DBD58);
    AddFloat(lbl_805DE640, &mCatchSpread, lbl_805DE64C, lbl_805DE654);
    AddBool(lbl_805DE658, &mJuggle, lbl_805DCD3C, lbl_805DBD58);
    AddBool(lbl_805DE660, &mBackHand, lbl_805DCD3C, lbl_805DBD58);
    AddBool(lbl_805DE66C, &mBareHand, lbl_805DCD3C, lbl_805DBD58);
    AddBool(lbl_805DE678, &mOverShoulder, lbl_805DCD3C, lbl_805DBD58);
    AddBool(lbl_805DE688, &mUseDuration, 0, lbl_805DBD58);
    AddBool(lbl_805DE694, &mDrop, lbl_805DCD3C, lbl_805DBD58);
}

// Records the duration when requested and delivers the event.
void cCatchBall::Dispatch(cWarpObject* source, cLibNode* listener, float time, float duration)
{
    if (mUseDuration) {
        mDuration = duration;
    }
    cAnimationEvent::Dispatch(source, listener, time, duration);
}

// Selects the limb for the playback transform.
int cCatchBall::GetTransformLimb()
{
    return lbl_806EF9C4;
}

// Registers this marker under its class ID and constructs the inherited transform.
cTouchBase::cTouchBase() : cAnimationTransformMarker(TYPE_ID)
{
}

// Creates a marker on the main heap.
cTunables* cTouchBase::Create()
{
    return new (gMainHeap) cTouchBase;
}

// Exposes the contact limb as an enumerated setting.
void cTouchBase::Register()
{
    AddEnum(lbl_805DE69C, &mLimb, lbl_805DE6AC, 0);
}

// Selects the limb for the playback transform.
int cTouchBase::GetTransformLimb()
{
    signed char limb;
    switch (mLimb) {
    default:
    case 0:
        limb = lbl_806EF9CB;
        break;
    case 1:
        limb = lbl_806EF9CA;
        break;
    case 2:
        limb = lbl_806EF9C9;
        break;
    case 3:
        limb = lbl_806EF9C6;
        break;
    case 4:
        limb = lbl_806EF9C7;
        break;
    }
    return limb;
}

// Registers this marker under its class ID and constructs the inherited transform.
cTagRunner::cTagRunner() : cAnimationTransformMarker(TYPE_ID)
{
}

// Creates a marker on the main heap.
cTunables* cTagRunner::Create()
{
    return new (gMainHeap) cTagRunner;
}

// Exposes the direction and spread allowed for the tag.
void cTagRunner::Register()
{
    AddInt(lbl_805DE6DC, &mTagDirection, lbl_805DE634, lbl_805DBD58);
    AddInt(lbl_805DE6EC, &mTagSpread, lbl_805DE64C, lbl_805DE654);
}

// Selects the limb for the playback transform.
int cTagRunner::GetTransformLimb()
{
    return lbl_806EF9C9;
}

// Registers this marker under its class ID and constructs the inherited transform.
cAccessorize::cAccessorize() : cAnimationTransformMarker(TYPE_ID), mBatInHand(false)
{
}

// Creates a marker on the main heap.
cTunables* cAccessorize::Create()
{
    return new (gMainHeap) cAccessorize;
}

// Lets the marker specify whether a bat is held.
void cAccessorize::Register()
{
    AddBool(lbl_805DE7C8, &mBatInHand, 0, 0);
}

// Selects the limb for the playback transform.
int cAccessorize::GetTransformLimb()
{
    return lbl_806EF9C4;
}
