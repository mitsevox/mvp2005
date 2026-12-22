// fereplayenter.h: REPLAYENTER, the wipe that leads into a replay.
#ifndef FEREPLAYENTER_H
#define FEREPLAYENTER_H

#include "common/frontend/fescreen.h"

class cFEScreenAnim;

// The team logo that sweeps over the picture before a replay.
class cFEReplayEnter : public cFEMenuScreen {
public:
    cFEReplayEnter(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void OnEnter();
    virtual void Update();

private:
    void ShowTeam(cFEElement* element, int team);

    cFEScreenAnim* mWipe;
};

#endif
