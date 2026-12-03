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

#endif
