#ifndef ANIMATIONEVENT_H
#define ANIMATIONEVENT_H

#include "gamelib/tunables.h"

class cLibNode;
class cWarpObject;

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
    virtual int Slot10();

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
    virtual int GetEventType();
    // Supplies the kind specific to this marker class.
    virtual int GetMarkerKind() = 0;
};

// Delivers a marker event to the target chain and the optional listener.
extern "C" void fn_8037893C(cWarpObject* target, int event, cAnimationEvent* marker,
                            int eventValue, cLibNode* listener);

#endif
