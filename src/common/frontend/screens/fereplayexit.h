// fereplayexit.h: REPLAYEXIT, the wipe that leads out of a replay.
#ifndef FEREPLAYEXIT_H
#define FEREPLAYEXIT_H

#include "common/frontend/fescreen.h"

// The team logo that sweeps over the picture after a replay.
class cFEReplayExit : public cFEMenuScreen {
public:
    cFEReplayExit(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void OnEnter();
    virtual void Update();

private:
    void ShowTeam(cFEElement* element, int team);
};

#endif
