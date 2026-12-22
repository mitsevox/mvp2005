#ifndef BLENDEVENTS_H
#define BLENDEVENTS_H

#include "common/animation/animationevent.h"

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
    virtual void Slot8();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the hand animation notification.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { TYPE_ID = 0xA35FB088, MARKER_KIND = 21, DEFAULT_ANIMATION = 0x5798D3FB };
    unsigned int mAnimState;
};

// Runtime tuning type IDs computed by the animation unit initializer.
extern unsigned int lbl_8068D5D0;
extern unsigned int lbl_8068D5D4;
extern unsigned int lbl_8068D5D8;
extern unsigned int lbl_8068D5DC;

// Selects the idle position for the hand animation.
class cHandAnimIdle : public cAnimationMarker {
public:
    cHandAnimIdle();
    // Uses the shared animation-event cleanup.
    virtual ~cHandAnimIdle() {}
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the type ID computed by the animation unit initializer.
    virtual unsigned int GetTypeId() { return lbl_8068D5D0; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 22 };
    static const char* ClassName();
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
    virtual unsigned int GetTypeId() { return lbl_8068D5D4; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 23 };
    static const char* ClassName();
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
    virtual unsigned int GetTypeId() { return lbl_8068D5D8; }
    virtual cTunables* Create();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 24 };
    static const char* ClassName();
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
    virtual unsigned int GetTypeId() { return lbl_8068D5DC; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification for this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 32 };
    static const char* ClassName();
    bool mHeadTracking;
    float mDurationSeconds;
    float mSecondsToTurn;
};

extern unsigned int lbl_8068D5C0;

// Marks the end of the slide in the animation.
class cEndSlide : public cAnimationMarker {
public:
    cEndSlide();
    // Uses the shared animation-event cleanup.
    virtual ~cEndSlide() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return lbl_8068D5C0; }
    virtual cTunables* Create();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 17 };
    static const char* ClassName();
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
    virtual int GetTransformLimb();
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 9; }

private:
    enum { TYPE_ID = 0x2F71A764 };
    float mThrowSpeedMPH;
    int mThrowDifficulty;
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
    virtual int GetTransformLimb();
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 10; }
    virtual void Dispatch(cWarpObject* source, cLibNode* listener, float time, float duration);

    // The settings the choosers weigh a catch by.
    float GetDirection() const { return mDirection; }
    float GetCatchSpread() const { return mCatchSpread; }
    bool IsOverShoulder() const { return mOverShoulder; }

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
    virtual int GetTransformLimb();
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
    virtual int GetTransformLimb();
    // Uses the current transform of the selected limb.
    virtual bool UseLimbTransform() { return true; }
    // Selects this marker’s notification code.
    virtual int GetMarkerKind() { return 26; }

private:
    enum { TYPE_ID = 0x9E3C3363 };
    bool mBatInHand;
};

#endif
