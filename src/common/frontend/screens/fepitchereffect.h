// fepitchereffect.h: PITCHEREFFECT, how the pitcher took a visit to the mound.
#ifndef FEPITCHEREFFECT_H
#define FEPITCHEREFFECT_H

#include "common/frontend/fescreen.h"

// What the manager's visit to the mound has done for the pitcher.
class cFEPitcherEffect : public cFEMenuScreen {
public:
    cFEPitcherEffect(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void OnEnter();
};

#endif
