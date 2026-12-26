// febackground.h: BACKGROUND, one of the menu screens. The factory (0x800BCF98) builds
// cFEBackground for that name.
#ifndef FEBACKGROUND_H
#define FEBACKGROUND_H

#include "common/frontend/fescreen.h"

// What stands behind the menus. It has no code of its own: the layout has all of it.
class cFEBackground : public cFEMenuScreen {
public:
    cFEBackground(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);
};

#endif
