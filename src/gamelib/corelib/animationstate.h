// animationstate.h: the state a player is in, for a choice of an animation. The header is here because
// its functions stand in the core library's object. Every name here is ours (evidence.tsv).
#ifndef CORELIB_ANIMATIONSTATE_H
#define CORELIB_ANIMATIONSTATE_H

#include "common/animation/choice.h"
#include "eagl/transform.h"

class cAnimationWarp;

// Where a player stands and which animation they are in, for working out an animation before it
// plays. mFlags says which parts were given; the player's own values serve for the others.
// In progress: 0xA4..0xBB are unknown.
class cAnimationState {
public:
    // The parts given (mFlags).
    enum {
        kHasTransform = 1,
        kHasTime = 2,
        kHasChoice = 4,
        kHasKind = 8,
        kHasWarps = 0x20,
        kHasAll = 0x2F
    };

    cAnimationState() : mKindId(0), mFlags(0) {}

    COORD3 GetPosition();
    void SetPosition(const COORD3& position);
    // The way it faces in radians: -atan2(z, x) of the first row.
    float GetHeading();
    void SetHeading(float heading);

    EAGL::Transform mTransform; // 0x00
    float mTime;                // 0x40 how far into the animation, in seconds
    cChoice mChoice;            // 0x44 the animations being played
    unsigned int mKindId;       // 0xA0 the animation's name hash
    COORD3 mPositionA4;         // 0xA4 a copy of the player's 0x93C
    cAnimationWarp* mWarps[3];  // 0xB0 the warps of the animation, 0 for none
    int mFlags;                 // 0xBC
};

#endif
