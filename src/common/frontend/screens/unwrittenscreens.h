// unwrittenscreens.h: screens whose code is not written yet. The screen factory
// (fescreenfactory.cpp) makes them all the same, so each stands here with its constructor and its
// size and nothing else. A screen leaves this file for its own when its code is written.
#ifndef UNWRITTENSCREENS_H
#define UNWRITTENSCREENS_H

#include "common/frontend/fescreen.h"

// BACKGROUND.
class cFEBackground : public cFEMenuScreen {
public:
    cFEBackground(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);
};

#endif
