// fehudpanel.h: HUDLEFT, HUDRIGHT, PLAYERGRP and TEAMSMATCHUP, parts of the picture during a
// game. The factory (0x800BCF98) builds the same class for all of them; its name is ours
// (evidence.tsv).
#ifndef FEHUDPANEL_H
#define FEHUDPANEL_H

#include "common/frontend/fescreen.h"

// A panel that has nothing to do but move in and out.
class cFEHudPanel : public cFEMenuScreen {
public:
    cFEHudPanel(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Update();
    // The pointer goes through the panel to what is under it.
    virtual bool CheckPointer(cFEScreen* screen) { return false; }
};

#endif
