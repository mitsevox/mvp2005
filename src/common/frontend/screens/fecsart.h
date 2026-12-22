// fecsart.h: CSART, one of the menu screens. The factory (0x800BCF98) builds cFECsArt for that
// name.
#ifndef FECSART_H
#define FECSART_H

#include "common/frontend/fescreen.h"

// A screen of the stadium builder with nothing to choose: the only way on is back. In progress.
class cFECsArt : public cFEMenuScreen {
public:
    cFECsArt(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);
    virtual ~cFECsArt() {}

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
};

#endif
