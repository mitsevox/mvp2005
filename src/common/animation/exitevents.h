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

#endif
