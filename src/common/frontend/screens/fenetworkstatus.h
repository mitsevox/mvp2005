// fenetworkstatus.h: NETWORKSTATUS, a screen of which only the constructor and the destructor are
// left. The factory (0x800BCF98) builds it for that name, which gives the class its name.
#ifndef FENETWORKSTATUS_H
#define FENETWORKSTATUS_H

#include "common/frontend/fescreen.h"

// It is hidden, whatever the layout file asks for, and does nothing of its own.
class cFENetworkStatus : public cFEMenuScreen {
public:
    cFENetworkStatus(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
        : cFEMenuScreen(name, false, enabled, x, y, width, height, layer) {}
    virtual ~cFENetworkStatus() {}
};

#endif
