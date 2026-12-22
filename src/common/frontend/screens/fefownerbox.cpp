#include "common/frontend/screens/fefownerbox.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFOwnerBox::cFEFOwnerBox(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
}

// Finds the menu in the layout.
void cFEFOwnerBox::Init() {
    cFEMenuScreen::Init();
    mMenu = Get("MENU", true)->AsGridGroup();
}

// Moves down in the menu.
bool cFEFOwnerBox::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOwnerBox::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFOwnerBox::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOwnerBox::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}
