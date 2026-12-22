#include "common/frontend/screens/febuyteamassets.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEBuyTeamAssets::cFEBuyTeamAssets(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
}

// Has nothing of its own to do each frame.
void cFEBuyTeamAssets::Update() {
    cFEMenuScreen::Update();
}

// A pick with the pointer runs command 1 of the navigation bar.
bool cFEBuyTeamAssets::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(1, 0);
    return true;
}

// Moves up in the list of things.
bool cFEBuyTeamAssets::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of things stops scrolling.
bool cFEBuyTeamAssets::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}

// Moves down in the list of things.
bool cFEBuyTeamAssets::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of things stops scrolling.
bool cFEBuyTeamAssets::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}
