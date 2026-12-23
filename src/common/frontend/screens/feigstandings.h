// feigstandings.h: IGSTANDINGS, the standings during a game.
#ifndef FEIGSTANDINGS_H
#define FEIGSTANDINGS_H

#include "common/frontend/fescreen.h"

// All that it shows is in its layout.
class cFEIGStandings : public cFEMenuScreen {
public:
    cFEIGStandings(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void OnEnter();
};

#endif
