// cCycleTimeWarp takes its name from its retail tuning record. In progress: the playback
// adjustment is declared for the warp interface.
#ifndef CYCLEWARP_H
#define CYCLEWARP_H

#include "common/animation/animationwarp.h"

// Lets several parts of a motion share a common playback-time adjustment.
class cCycleTimeWarp : public cAnimationWarp {
public:
    cCycleTimeWarp();
    virtual ~cCycleTimeWarp();
    virtual void Register();

    // Gives the name used to identify this kind of warp in tuning data.
    virtual const char* GetName() { return sName; }
    // The hash of "cCycleTimeWarp".
    virtual unsigned int GetTypeId() { return 0x395EE741; }
    virtual cTunables* Create();

    virtual void AdjustTime(cWarpPlayback* playback, cWarpPlaybackState* state,
                            cChooseContext* context);

private:
    static const char* sName;
    bool mEnabled;  // 0x04 enables cycle-time adjustment
};

#endif
