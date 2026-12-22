#include "common/frontend/screens/feincstate.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEIncState::cFEIncState(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mUnk138 = 0;
}

// Moves down in the list of amounts.
bool cFEIncState::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEIncState::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEIncState::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEIncState::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
