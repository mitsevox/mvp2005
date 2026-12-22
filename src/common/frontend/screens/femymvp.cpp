#include "common/frontend/screens/femymvp.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEMyMvp::cFEMyMvp(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
}

// Moves up in the menu.
bool cFEMyMvp::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEMyMvp::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEMyMvp::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEMyMvp::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}
