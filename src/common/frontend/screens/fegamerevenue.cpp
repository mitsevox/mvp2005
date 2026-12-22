#include "common/frontend/screens/fegamerevenue.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEGameRevenue::cFEGameRevenue(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mUnk138 = 0;
}

// Moves down in the list of amounts.
bool cFEGameRevenue::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEGameRevenue::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEGameRevenue::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEGameRevenue::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
