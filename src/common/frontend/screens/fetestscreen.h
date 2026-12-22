// fetestscreen.h: TESTSCREEN, one of the menu screens. The factory (0x800BCF98) builds
// cFETestScreen for that name.
#ifndef FETESTSCREEN_H
#define FETESTSCREEN_H

#include "common/frontend/fescreen.h"

class cFENavBar;

// A screen for tests. In progress.
class cFETestScreen : public cFEMenuScreen {
public:
    cFETestScreen(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);

private:
    cFENavBar* mNavBar;
};

#endif
