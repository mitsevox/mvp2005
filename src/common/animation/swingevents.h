#ifndef SWINGEVENTS_H
#define SWINGEVENTS_H

#include "common/animation/animationevent.h"

// Retail name getters identify these markers. Each factory allocates only the
// four-byte tuning record inherited by the marker.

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

#endif
