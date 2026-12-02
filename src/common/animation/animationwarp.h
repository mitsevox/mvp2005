// animationwarp.h: the shared base of the animation warp tuning records. The base and its
// virtual method names are inferred from the retail tables and playback calls.
#ifndef ANIMATIONWARP_H
#define ANIMATIONWARP_H

#include "gamelib/tunables.h"

class cChooseContext;
class cChooseTarget;
class cWarpObject;
struct cWarpPlayback;
struct cWarpPlaybackState;

// Animation warps adjust a player's timing or placement while playing a recorded motion.
class cAnimationWarp : public cTunables {
public:
    // Registers the derived warp's type with the tuning system.
    cAnimationWarp(unsigned int typeId) : cTunables(typeId) {}
    virtual ~cAnimationWarp();

    // Captures any player state the warp needs at the start of playback.
    virtual void Begin(cWarpPlaybackState* state, cChooseContext* context);
    // Adjusts the time used to play the selected motions.
    virtual void AdjustTime(cWarpPlayback* playback, cWarpPlaybackState* state,
                            cChooseContext* context);
    // Updates the player's pose using the active playback records.
    virtual void Apply(cWarpPlayback* playback, cWarpPlaybackState* state,
                       cChooseContext* context, cWarpObject* object);
    // Supplies the target that the motion should reach.
    virtual void SetTarget(cChooseContext* context, cChooseTarget* target);
};

#endif
