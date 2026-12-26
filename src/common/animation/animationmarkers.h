#ifndef ANIMATIONMARKERS_H
#define ANIMATIONMARKERS_H

#include "common/animation/animationevent.h"
#include "common/assetmanager/skeletonnodes.h"

// The events an animation can carry: each marks a moment of the animation, such as the ball leaving
// the hand, and is sent to the player as the animation reaches it.

// Records the selected dirt locations for an animation event.
class cDirtEvent : public cAnimationMarker {
public:
    cDirtEvent();
    // Uses the shared animation-event cleanup.
    virtual ~cDirtEvent() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return "cDirtEvent"; }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xF8FAD63D, MARKER_KIND = 25 };

public:
    // The places the uniform gets dirty, then where it tears.
    bool mLeftButt;
    bool mRightButt;
    bool mLeftQuad;
    bool mRightQuad;
    bool mLeftShin;
    bool mRightShin;
    bool mChest;
    bool mFrontLeftRip;
    bool mFrontRightRip;
    bool mBackLeftRip;
    bool mBackRightRip;
};

// Identifies the spectacular animation marker.
class cSpectacularAnimation : public cAnimationMarker {
public:
    cSpectacularAnimation();
    // Uses the shared animation-event cleanup.
    virtual ~cSpectacularAnimation() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return "cSpectacularAnimation"; }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x429055BF, MARKER_KIND = 29 };
};

// Identifies the celebration marker on the way to first base.
class cSignatureHRToFirstCelebration : public cAnimationMarker {
public:
    cSignatureHRToFirstCelebration();
    // Uses the shared animation-event cleanup.
    virtual ~cSignatureHRToFirstCelebration() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return "cSignatureHRToFirstCelebration"; }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xE80DB2C7, MARKER_KIND = 41 };
};

// Marks an accessory state change during playback.
class cAccessorize : public cAnimationTransformMarker {
public:
    cAccessorize();
    // Uses the shared transform-event cleanup.
    virtual ~cAccessorize() {}
    // Identifies the marker in the tuning registry.
    virtual const char* GetName() { return "cAccessorize"; }
    // Supplies the class hash to the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 26; }
    virtual int GetTransformLimb() { return cSkeletonNodes::sLConstraint; }
    // Uses the current transform of the selected limb.
    virtual bool UseLimbTransform() { return true; }

    // Whether the bat goes back to the player's hands, not to where the marker is.
    bool IsBatInHand() const { return mBatInHand; }

private:
    enum { TYPE_ID = 0x9E3C3363 };
    bool mBatInHand;
};

// Marks a throw release and carries its speed and difficulty.
class cReleaseBall : public cAnimationTransformMarker {
public:
    cReleaseBall();
    // Uses the shared transform-event cleanup.
    virtual ~cReleaseBall() {}
    // Identifies the marker in the tuning registry.
    virtual const char* GetName() { return "cReleaseBall"; }
    // Supplies the class hash to the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual int GetTransformLimb() { return cSkeletonNodes::sRConstraint; }
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 9; }

    // How hard the ball is thrown.
    float GetThrowSpeedMPH() const { return mThrowSpeedMPH; }
    // How hard the throw is to make.
    int GetThrowDifficulty() const { return mThrowDifficulty; }

private:
    enum { TYPE_ID = 0x2F71A764 };
    float mThrowSpeedMPH;
    int mThrowDifficulty;
};

// Marks the contact phase of a batting swing.
class cSwingContactPhase : public cAnimationMarker {
public:
    cSwingContactPhase();
    // Tears down the contact-phase tuning record.
    virtual ~cSwingContactPhase() {}
    // Supplies the authored tuning name for the contact phase.
    virtual const char* GetName() { return "cSwingContactPhase"; }
    // Identifies the contact-phase tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the contact-phase notification during playback.
    virtual int GetMarkerKind() { return 2; }

private:
    enum { TYPE_ID = 0x9DB287CD };
};

// Marks the non-contact phase of a mistimed swing.
class cSwingMisTimedNonContactPhase : public cAnimationMarker {
public:
    cSwingMisTimedNonContactPhase();
    // Tears down the mistimed-swing tuning record.
    virtual ~cSwingMisTimedNonContactPhase() {}
    // Supplies the authored tuning name for this phase.
    virtual const char* GetName() { return "cSwingMisTimedNonContactPhase"; }
    // Identifies the mistimed-swing tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the mistimed non-contact notification during playback.
    virtual int GetMarkerKind() { return 6; }

private:
    enum { TYPE_ID = 0xA47337B4 };
};

// Marks the sweet spot in a batting swing.
class cSwingSweetSpot : public cAnimationMarker {
public:
    cSwingSweetSpot();
    // Tears down the sweet-spot tuning record.
    virtual ~cSwingSweetSpot() {}
    // Supplies the authored tuning name for the sweet spot.
    virtual const char* GetName() { return "cSwingSweetSpot"; }
    // Identifies the sweet-spot tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the sweet-spot notification during playback.
    virtual int GetMarkerKind() { return 3; }

private:
    enum { TYPE_ID = 0xC45471DE };
};

// Marks the bat crossing the strike plane.
class cSwingBreaksStrikePlane : public cAnimationMarker {
public:
    cSwingBreaksStrikePlane();
    // Tears down the strike-plane tuning record.
    virtual ~cSwingBreaksStrikePlane() {}
    // Supplies the authored tuning name for the strike-plane marker.
    virtual const char* GetName() { return "cSwingBreaksStrikePlane"; }
    // Identifies the strike-plane tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the strike-plane notification during playback.
    virtual int GetMarkerKind() { return 1; }

private:
    enum { TYPE_ID = 0x4881D4AA };
};

// Marks completion of the swing animation.
class cSwingComplete : public cAnimationMarker {
public:
    cSwingComplete();
    // Uses the shared animation-event cleanup.
    virtual ~cSwingComplete() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return "cSwingComplete"; }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xFCF3F4A9, MARKER_KIND = 4 };
};

// Describes a catch event and the settings it supplies to the listener.
class cCatchBall : public cAnimationTransformMarker {
public:
    cCatchBall();
    // Uses the shared transform-event cleanup.
    virtual ~cCatchBall() {}
    // Identifies the marker in the tuning registry.
    virtual const char* GetName() { return "cCatchBall"; }
    // Supplies the class hash to the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual int GetTransformLimb() { return cSkeletonNodes::sLConstraint; }
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 10; }
    virtual void Dispatch(cWarpObject* source, cLibNode* listener, float time, float duration);

    // The settings the choosers weigh a catch by.
    int GetCatchType() const { return mCatchType; }
    int GetDifficulty() const { return mDifficulty; }
    float GetDirection() const { return mDirection; }
    float GetCatchSpread() const { return mCatchSpread; }
    bool IsJuggle() const { return mJuggle; }
    bool IsBackHand() const { return mBackHand; }
    bool IsBareHand() const { return mBareHand; }
    bool IsOverShoulder() const { return mOverShoulder; }
    bool IsDrop() const { return mDrop; }
    // Whether the catch lasts for a time, and how long.
    bool UsesDuration() const { return mUseDuration; }
    float GetDuration() const { return mDuration; }

    enum { TYPE_ID = 0x971949A6 };

private:
    int mCatchType;
    int mDifficulty;
    float mDirection;
    float mCatchSpread;
    bool mJuggle;
    bool mBackHand;
    bool mBareHand;
    bool mOverShoulder;
    bool mUseDuration;
    bool mDrop;
    float mDuration;
};

// Marks a base contact using the selected limb.
class cTouchBase : public cAnimationTransformMarker {
public:
    cTouchBase();
    // Uses the shared transform-event cleanup.
    virtual ~cTouchBase() {}
    // Identifies the marker in the tuning registry.
    virtual const char* GetName() { return "cTouchBase"; }
    // Supplies the class hash to the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual int GetTransformLimb();
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 27; }

    enum { TYPE_ID = 0x8BF0ACA6 };

private:
    int mLimb;
};

// Marks the animation's first contact with a base.
class cFirstTouchBase : public cAnimationMarker {
public:
    cFirstTouchBase();
    // Uses the shared animation-event cleanup.
    virtual ~cFirstTouchBase() {}
    // Identifies the base-contact marker in animation data.
    virtual const char* GetName() { return "cFirstTouchBase"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // The first-touch marker has no optional settings.
    virtual void Register();
    // Selects the notification for the initial base contact.
    virtual int GetMarkerKind() { return 39; }

private:
    enum { TYPE_ID = 0xCF4ABDEE };
};

// Describes the direction and spread of a runner tag.
class cTagRunner : public cAnimationTransformMarker {
public:
    cTagRunner();
    // Uses the shared transform-event cleanup.
    virtual ~cTagRunner() {}
    // Identifies the marker in the tuning registry.
    virtual const char* GetName() { return "cTagRunner"; }
    // Supplies the class hash to the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual int GetTransformLimb() { return cSkeletonNodes::sRHand; }
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 28; }

    // The settings the choosers weigh a tag by.
    int GetTagDirection() const { return mTagDirection; }
    int GetTagSpread() const { return mTagSpread; }

    enum { TYPE_ID = 0x440397DE };

private:
    int mTagDirection;
    int mTagSpread;
};

// The first of three named blend points used to time parts of an animation.
// Retail supplies the name. The factory allocates only the inherited record.
class cBlend1 : public cAnimationMarker {
public:
    cBlend1();
    // Uses the shared animation-event cleanup.
    virtual ~cBlend1() {}
    // Identifies the first blend point in animation data.
    virtual const char* GetName() { return "cBlend1"; }
    // Selects this marker's tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Uses the same playback event kind as the other blend points.
    virtual int GetMarkerKind() { return 11; }

private:
    enum { TYPE_ID = 0x6A552F3E };
};

// The second named blend point. Retail supplies the name and the factory size.
class cBlend2 : public cAnimationMarker {
public:
    cBlend2();
    // Uses the shared animation-event cleanup.
    virtual ~cBlend2() {}
    // Identifies the second blend point in animation data.
    virtual const char* GetName() { return "cBlend2"; }
    // Selects this marker's tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Uses the same playback event kind as the other blend points.
    virtual int GetMarkerKind() { return 11; }

private:
    enum { TYPE_ID = 0x6A552F3F };
};

// The third named blend point. Retail supplies the name and the factory size.
class cBlend3 : public cAnimationMarker {
public:
    cBlend3();
    // Uses the shared animation-event cleanup.
    virtual ~cBlend3() {}
    // Identifies the third blend point in animation data.
    virtual const char* GetName() { return "cBlend3"; }
    // Selects this marker's tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Uses the same playback event kind as the other blend points.
    virtual int GetMarkerKind() { return 11; }

private:
    enum { TYPE_ID = 0x6A552F40 };
};

// Marks movement to the left.
class cLeft : public cAnimationMarker {
public:
    cLeft();
    // Uses the shared animation-event cleanup.
    virtual ~cLeft() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cLeft"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x0F29E213, MARKER_KIND = 13 };
    float mPlayerSpeed;
    float mPlayerLeaning;
};

// An animation marker for a slide. Retail supplies the name and the factory size.
class cSlide : public cAnimationMarker {
public:
    cSlide();
    // Uses the shared animation-event cleanup.
    virtual ~cSlide() {}
    // Identifies the slide marker in animation data.
    virtual const char* GetName() { return "cSlide"; }
    // Selects this marker's tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Distinguishes a slide from the blend playback events.
    virtual int GetMarkerKind() { return 12; }

private:
    enum { TYPE_ID = 0xF4E8B1B9 };
};

// Marks movement to the right.
class cRight : public cAnimationMarker {
public:
    cRight();
    // Uses the shared animation-event cleanup.
    virtual ~cRight() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cRight"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xF4D4EC26, MARKER_KIND = 14 };
    float mPlayerSpeed;
    float mPlayerLeaning;
};

// Marks the action when a pitch hits the batter.
class cHitByPitch : public cAnimationMarker {
public:
    cHitByPitch();
    // Uses the shared animation-event cleanup.
    virtual ~cHitByPitch() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cHitByPitch"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x6EC29540, MARKER_KIND = 15 };
    int mHitWhere;
};

// Marks the start of a batting swing.
class cStartSwing : public cAnimationMarker {
public:
    cStartSwing();
    // Uses the shared animation-event cleanup.
    virtual ~cStartSwing() {}
    // Identifies the swing-start marker in animation data.
    virtual const char* GetName() { return "cStartSwing"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the swing-start notification during playback.
    virtual int GetMarkerKind() { return 16; }

private:
    enum { TYPE_ID = 0x772C427E };
};

// Marks the end of the slide in the animation.
class cEndSlide : public cAnimationMarker {
public:
    cEndSlide();
    // Uses the shared animation-event cleanup.
    virtual ~cEndSlide() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 17 };
    static const char* ClassName() { return "cEndSlide"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
};

// Marks the start of a warp in the animation.
class cBeginWarp : public cAnimationMarker {
public:
    cBeginWarp();
    // Uses the shared animation-event cleanup.
    virtual ~cBeginWarp() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 30 };
    static const char* ClassName() { return "cBeginWarp"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
};

// Marks an animation point where a warp can end.
class cEndWarp : public cAnimationMarker {
public:
    cEndWarp();
    // Uses the shared animation-event cleanup.
    virtual ~cEndWarp() {}
    // Identifies the warp end marker used by animation tuning.
    virtual const char* GetName() { return "cEndWarp"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the warp-end notification during playback.
    virtual int GetMarkerKind() { return 31; }

    enum { TYPE_ID = 0xA0756559 };
};

// Selects the facial animation state during playback.
class cFacialAnim : public cAnimationMarker {
public:
    cFacialAnim();
    // Uses the shared animation-event cleanup.
    virtual ~cFacialAnim() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cFacialAnim"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x9672E08D, MARKER_KIND = 18 };
    unsigned int mAnimState;
};

// Selects which hat notification playback sends.
class cHatAnim : public cAnimationMarker {
public:
    cHatAnim();
    // Uses the shared animation-event cleanup.
    virtual ~cHatAnim() {}
    // Identifies this tuning record by name.
    virtual const char* GetName() { return "cHatAnim"; }
    // Identifies this tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Identifies the normal hat notification.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x6A26B94A, MARKER_KIND = 19, LAUNCH_MARKER_KIND = 20 };
    bool mLaunchHat;
};

// Selects the hand animation state supplied to playback.
class cHandAnim : public cAnimationMarker {
public:
    cHandAnim();
    // Uses the shared animation-event cleanup.
    virtual ~cHandAnim() {}
    // Identifies this tuning record by name.
    virtual const char* GetName() { return "cHandAnim"; }
    // Identifies this tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the hand animation notification.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xA35FB088, MARKER_KIND = 21, DEFAULT_ANIMATION = 0x5798D3FB };
    unsigned int mAnimState;
};

// Selects the idle position for the hand animation.
class cHandAnimIdle : public cAnimationMarker {
public:
    cHandAnimIdle();
    // Uses the shared animation-event cleanup.
    virtual ~cHandAnimIdle() {}
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the type ID computed by the animation unit initializer.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 22 };
    static const char* ClassName() { return "cHandAnimIdle"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
};

// Selects the closed position for the hand animation.
class cHandAnimClosed : public cAnimationMarker {
public:
    cHandAnimClosed();
    // Uses the shared animation-event cleanup.
    virtual ~cHandAnimClosed() {}
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the type ID computed by the animation unit initializer.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 23 };
    static const char* ClassName() { return "cHandAnimClosed"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
};

// Selects the ball-holding position for the hand animation.
class cHandAnimHoldBall : public cAnimationMarker {
public:
    cHandAnimHoldBall();
    // Uses the shared animation-event cleanup.
    virtual ~cHandAnimHoldBall() {}
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the type ID computed by the animation unit initializer.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 24 };
    static const char* ClassName() { return "cHandAnimHoldBall"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
};

// Exposes the flag and timing for head tracking.
class cHeadTracking : public cAnimationMarker {
public:
    cHeadTracking();
    // Uses the shared animation-event cleanup.
    virtual ~cHeadTracking() {}
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the type ID computed by the animation unit initializer.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

    // Whether the head follows the ball, for how long, and how fast it turns to it.
    bool IsHeadTracking() const { return mHeadTracking; }
    float GetDurationSeconds() const { return mDurationSeconds; }
    float GetSecondsToTurn() const { return mSecondsToTurn; }

private:
    enum { MARKER_KIND = 32 };
    static const char* ClassName() { return "cHeadTracking"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
    bool mHeadTracking;
    float mDurationSeconds;
    float mSecondsToTurn;
};

// Marks switching the hand that holds the ball.
class cSwitchBallHand : public cAnimationMarker {
public:
    cSwitchBallHand();
    // Uses the shared animation-event cleanup.
    virtual ~cSwitchBallHand() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cSwitchBallHand"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

    // How long the ball takes to get to the other hand.
    float GetDurationSeconds() const { return mDurationSeconds; }

private:
    enum { TYPE_ID = 0x54BEBC90, MARKER_KIND = 33 };
    float mDurationSeconds;
};

// Marks the end of a checked swing.
class cEndCheckSwing : public cAnimationMarker {
public:
    cEndCheckSwing();
    // Uses the shared animation-event cleanup.
    virtual ~cEndCheckSwing() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cEndCheckSwing"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xD76C1AC5, MARKER_KIND = 5 };
};

class cPlayer;

// What an audio trigger is for. The names are EA's, from the list that the tuning record offers; the
// prefix is ours.
enum AudioTriggerType {
    AUDIO_TRIGGER_UMPIRE_SAFE,
    AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE,
    AUDIO_TRIGGER_UMPIRE_OUT,
    AUDIO_TRIGGER_UMPIRE_OUT_CLOSE,
    AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING,
    AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING,
    AUDIO_TRIGGER_UMPIRE_BALL,
    AUDIO_TRIGGER_UMPIRE_STRIKE,
    AUDIO_TRIGGER_UMPIRE_FOUL,
    AUDIO_TRIGGER_UMPIRE_WALK,
    AUDIO_TRIGGER_FIELDER_CALL_BALL,
    AUDIO_TRIGGER_RELAY_CALL_BALL
};

// Tuning record for a playback audio notification. In progress.
class cAudioTrigger : public cAnimationMarker {
public:
    cAudioTrigger();
    // Uses the shared animation-event cleanup.
    virtual ~cAudioTrigger() {}
    // Identifies this tuning record by name.
    virtual const char* GetName() { return "cAudioTrigger"; }
    // Identifies this tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the audio-trigger notification.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x9F4A38CE, MARKER_KIND = 34 };

public:
    int mTriggerType; // 0x04 an AudioTriggerType
    cPlayer* mPlayer; // 0x08 the player whose animation has the trigger
};

// Starts the paired move identified by its animation state.
class cLaunchTwoManMove : public cAnimationMarker {
public:
    cLaunchTwoManMove();
    // Uses the shared animation-event cleanup.
    virtual ~cLaunchTwoManMove() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cLaunchTwoManMove"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x05A38D30, MARKER_KIND = 35 };
    unsigned int mAnimState;
};

// Marks the point where the animation drops the ball.
class cDropBall : public cAnimationMarker {
public:
    cDropBall();
    // Uses the shared animation-event cleanup.
    virtual ~cDropBall() {}
    // Identifies the ball-drop marker in animation data.
    virtual const char* GetName() { return "cDropBall"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the ball-drop notification during playback.
    virtual int GetMarkerKind() { return 36; }

private:
    enum { TYPE_ID = 0x122509F8 };
};

// Marks the period when player collisions are disabled.
class cNoPlayerCollisions : public cAnimationMarker {
public:
    cNoPlayerCollisions();
    // Uses the shared animation-event cleanup.
    virtual ~cNoPlayerCollisions() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cNoPlayerCollisions"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xDFE56471, MARKER_KIND = 37 };
};

// Marks the animation interval for a loose ball.
class cLooseBall : public cAnimationMarker {
public:
    cLooseBall();
    // Uses the shared animation-event cleanup.
    virtual ~cLooseBall() {}
    // Identifies this marker in the authored animation data.
    virtual const char* GetName() { return "cLooseBall"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects this marker's notification during playback.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0x3F4BF7C5, MARKER_KIND = 38 };
};

// Sets up the event for leaving an animation in a standing pose.
class cLeaveToStand : public cAnimationMarker {
public:
    cLeaveToStand();
    // Releases the shared animation-event record.
    virtual ~cLeaveToStand() {}
    // Supplies the name used to select the standing exit.
    virtual const char* GetName() { return "cLeaveToStand"; }
    // Identifies this exit in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Reports the marker kind shared by the animation exits.
    virtual int GetMarkerKind() { return 11; }

    enum { TYPE_ID = 0xFF0D1452 };
};

// Sets up the event for leaving an animation in a run.
class cLeaveToRun : public cAnimationMarker {
public:
    cLeaveToRun();
    // Releases the shared animation-event record.
    virtual ~cLeaveToRun() {}
    // Supplies the name used to select the running exit.
    virtual const char* GetName() { return "cLeaveToRun"; }
    // Identifies this exit in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Reports the marker kind shared by the animation exits.
    virtual int GetMarkerKind() { return 11; }

    enum { TYPE_ID = 0x989091AD };
};

// Sets up the event for leaving an animation with a throw.
class cLeaveToThrow : public cAnimationMarker {
public:
    cLeaveToThrow();
    // Releases the shared animation-event record.
    virtual ~cLeaveToThrow() {}
    // Supplies the name used to select the throwing exit.
    virtual const char* GetName() { return "cLeaveToThrow"; }
    // Identifies this exit in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Reports the marker kind shared by the animation exits.
    virtual int GetMarkerKind() { return 11; }

private:
    enum { TYPE_ID = 0xFF18E0CC };
};

// Sets up the event for leaving an animation with a tag.
class cLeaveToTag : public cAnimationMarker {
public:
    cLeaveToTag();
    // Releases the shared animation-event record.
    virtual ~cLeaveToTag() {}
    // Supplies the name used to select the tagging exit.
    virtual const char* GetName() { return "cLeaveToTag"; }
    // Identifies this exit in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Reports the marker kind shared by the animation exits.
    virtual int GetMarkerKind() { return 11; }

private:
    enum { TYPE_ID = 0x98909794 };
};

// Marks a late entry into an animation.
class cEnterLate : public cAnimationMarker {
public:
    cEnterLate();
    // Uses the shared animation-event cleanup.
    virtual ~cEnterLate() {}
    // Identifies the late-entry marker in animation data.
    virtual const char* GetName() { return "cEnterLate"; }
    // Identifies the tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the marker kind for late entry.
    virtual int GetMarkerKind() { return 11; }

    enum { TYPE_ID = 0x84CEBE2C };
};

// The action states, by number, as the tuning data names them.
#define ACTION_STATE_NAMES \
    "?,_dontcare_,_unchanged_,idle,idle_ready,pitch,walkback_pitcher,idle_pitcher,strafe,run," \
    "run_sharpturn,run_rundown,start_run,stop_run,stop_slide,stop_overrun,lead_stand," \
    "lead_advance,lead_retreat,lead_retreat_slide,catch_stand,catch_stand_strtch," \
    "catch_stand_dive,catch_stand_jump,catch_run,catch_run_dive,catch_run_jump,catch_climb," \
    "throw_stand,throw_run,tag_stand,tag_run,dbplay_ready,homeplate_collision," \
    "homeplate_collision_drop,"

// Supplies the requested action state to playback.
class cChangeActionState : public cAnimationMarker {
public:
    cChangeActionState();
    // Uses the shared animation-event cleanup.
    virtual ~cChangeActionState() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 40 };
    static const char* ClassName() { return "cChangeActionState"; }
    // Worked out as the game starts.
    static unsigned int sTypeId;
    int mActionState;
};

// Marks the point used to synchronize a collision.
class cCollisionSyncPoint : public cAnimationMarker {
public:
    cCollisionSyncPoint();
    // Uses the shared animation-event cleanup.
    virtual ~cCollisionSyncPoint() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xA5422C1B, MARKER_KIND = 11 };
    static const char* ClassName() { return "cCollisionSyncPoint"; }
};

#endif
