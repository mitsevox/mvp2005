#ifndef EXITEVENTS_H
#define EXITEVENTS_H

#include "common/animation/animationevent.h"

// Retail name getters identify these exits. Each factory allocates only the
// four-byte tuning record inherited by the marker.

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

private:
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

private:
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

private:
    enum { TYPE_ID = 0xA0756559 };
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

private:
    enum { TYPE_ID = 0x84CEBE2C };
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

private:
    enum { TYPE_ID = 0x54BEBC90, MARKER_KIND = 33 };
    float mDurationSeconds;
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
    int mTriggerType;
    char mPad08[4]; // Unknown trailing word included in the original allocation.
};

extern unsigned int lbl_8068D5E0;

// Supplies the requested action state to playback.
class cChangeActionState : public cAnimationMarker {
public:
    cChangeActionState();
    // Uses the shared animation-event cleanup.
    virtual ~cChangeActionState() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return lbl_8068D5E0; }
    virtual cTunables* Create();
    virtual void Register();
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 40 };
    static const char* ClassName();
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
    static const char* ClassName();
};

extern unsigned int lbl_8068D5C4;

// Marks the start of a warp in the animation.
class cBeginWarp : public cAnimationMarker {
public:
    cBeginWarp();
    // Uses the shared animation-event cleanup.
    virtual ~cBeginWarp() {}
    // Identifies the marker by name in the tuning registry.
    virtual const char* GetName() { return ClassName(); }
    // Supplies the marker's tuning ID.
    virtual unsigned int GetTypeId() { return lbl_8068D5C4; }
    virtual cTunables* Create();
    // Selects the notification specific to this marker.
    virtual int GetMarkerKind() { return MARKER_KIND; }

private:
    enum { MARKER_KIND = 30 };
    static const char* ClassName();
};

#endif
