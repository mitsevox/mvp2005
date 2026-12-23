// fepitcherinbull.h: PITCHERINBULL, the two pitchers who warm up.
#ifndef FEPITCHERINBULL_H
#define FEPITCHERINBULL_H

#include "common/frontend/fescreen.h"

// The two pitchers of a club who warm up at the same time.
class cFEPitcherInBull : public cFEMenuScreen {
public:
    cFEPitcherInBull(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void OnEnter();
    virtual void OnExit();
};

#endif
