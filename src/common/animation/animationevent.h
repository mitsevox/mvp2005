#ifndef ANIMATIONEVENT_H
#define ANIMATIONEVENT_H

#include "gamelib/tunables.h"
#include "common/animation/quaternion.h"
#include "gamelib/animlib/warpslots.h"

class cLibNode;

// Retail vtables and callers establish the shared event interfaces below.
// The event class and new method names are inferred.
class cAnimationTransformEvent;

// An animation tuning record that can deliver a notification during playback.
class cAnimationEvent : public cTunables {
public:
    // Registers a concrete event kind with the tuning system.
    cAnimationEvent(unsigned int typeId) : cTunables(typeId) {}
    // Uses the shared tuning-record cleanup.
    virtual ~cAnimationEvent() {}

    // A marker without settings has no tunable fields.
    virtual void Register();
    // Supplies the inherited tuning hook's default value of one.
    virtual int IsSelectable();

    // Supplies the code dispatched to an event listener.
    virtual int GetEventType() = 0;
    // Delivers the event during playback.
    virtual void Dispatch(cWarpObject* target, cLibNode* listener, float time, float duration);
    // Returns the event that accepts position and rotation, when present.
    virtual cAnimationTransformEvent* GetTransformEvent();
};

// A notification whose dispatch code is the authored marker kind.
class cAnimationMarker : public cAnimationEvent {
public:
    // Uses the concrete marker's type to register the event.
    cAnimationMarker(unsigned int typeId) : cAnimationEvent(typeId) {}
    // A marker owns no data beyond its event tuning record.
    virtual ~cAnimationMarker() {}

    // Supplies the marker's code to the event dispatcher.
    virtual int GetEventType() { return GetMarkerKind(); }
    // Supplies the kind specific to this marker class.
    virtual int GetMarkerKind() = 0;
};

// An event that carries a position and orientation for playback.
class cAnimationTransformEvent : public cAnimationEvent {
public:
    cAnimationTransformEvent(unsigned int typeId) : cAnimationEvent(typeId) {}
    virtual ~cAnimationTransformEvent() {}
    // Returns this event as the receiver for the authored transform.
    virtual cAnimationTransformEvent* GetTransformEvent() { return this; }
    // Selects the limb whose position and orientation are used.
    virtual int GetTransformLimb() = 0;
    // Requests the current limb orientation in addition to its position.
    virtual bool UseLimbTransform() { return false; }

    COORD3 GetPosition() const { return mPosition; }
    void GetTransform(COORD3* position, cQuat* orientation) const {
        *position = mPosition;
        *orientation = mOrientation;
    }
    void SetPosition(const COORD3& position) { mPosition = position; }
    void SetOrientation(const cQuat& orientation) { mOrientation = orientation; }

private:
    COORD3 mPosition;
    cQuat mOrientation;
};

// A posed event whose listener code comes from its marker kind.
class cAnimationTransformMarker : public cAnimationTransformEvent {
public:
    cAnimationTransformMarker(unsigned int typeId) : cAnimationTransformEvent(typeId) {}
    virtual ~cAnimationTransformMarker() {}
    // Supplies the concrete marker kind to the listener.
    virtual int GetEventType() { return GetMarkerKind(); }
    virtual int GetMarkerKind() = 0;
};

#endif
