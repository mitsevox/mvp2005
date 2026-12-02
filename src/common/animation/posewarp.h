#ifndef POSEWARP_H
#define POSEWARP_H

#include "common/animation/animationwarp.h"
#include "realcore/realmath.h"

// Locks an authored limb while shifting the player's pose. Retail names the class through
// the name query and tuning registry. In progress: the pose adjustment is external.
class cLimbLockWarp : public cAnimationWarp {
public:
    cLimbLockWarp();
    virtual ~cLimbLockWarp();
    virtual void Register();
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return sName; }
    // Selects the limb-lock tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cWarpPlaybackState* state, cChooseContext* context);
    virtual void Apply(cWarpPlayback* playback, cWarpPlaybackState* state,
                       cChooseContext* context, cWarpObject* object);

private:
    enum { TYPE_ID = 0x1CE0FF4F };
    static const char* sName;

    bool mEnabled;              // 0x04: enabled by default
    unsigned int mLimb;         // 0x08: hash of the limb to hold still
    bool mUseCurrentStartEnd;   // 0x0C: gates correction on the current start and end times
    bool mYWarp;                // 0x10: allows vertical correction
    bool mHeadingWarp;          // 0x14: also adjusts the player's heading
};

// Applies heading correction during playback. Retail names the class through the name query
// and tuning registry. In progress: the per-pose adjustment is external.
class cHeadingWarp : public cAnimationWarp {
public:
    cHeadingWarp();
    virtual ~cHeadingWarp();
    virtual void Register();
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return sName; }
    // Selects the heading tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cWarpPlaybackState* state, cChooseContext* context);
    virtual void Apply(cWarpPlayback* playback, cWarpPlaybackState* state,
                       cChooseContext* context, cWarpObject* object);

private:
    enum { TYPE_ID = 0x688FB392 };
    static const char* sName;

    bool mEnabled;         // 0x04: enabled by default
    COORD3 mStartPosition; // 0x08: player position at playback start
    float mStartHeading;   // 0x14: player heading at playback start
};

// The name pointer occupies the first word of this retail data block.
extern "C" const char* lbl_8061E89C;

// Applies translation correction during playback. Retail names the class through the name
// query and tuning registry. In progress: the per-pose adjustment is external.
class cTranslationWarp : public cAnimationWarp {
public:
    cTranslationWarp();
    virtual ~cTranslationWarp();
    virtual void Register();
    // Supplies the name used in the tuning registry.
    virtual const char* GetName() { return lbl_8061E89C; }
    // Selects the translation tuning record by its name hash.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cWarpPlaybackState* state, cChooseContext* context);
    virtual void Apply(cWarpPlayback* playback, cWarpPlaybackState* state,
                       cChooseContext* context, cWarpObject* object);

private:
    enum { TYPE_ID = 0xF394EA31 };

    bool mEnabled;         // 0x04: enabled by default
    COORD3 mStartPosition; // 0x08: player position at playback start
};

#endif
