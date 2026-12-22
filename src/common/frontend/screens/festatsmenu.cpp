#include "common/frontend/screens/festatsmenu.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFEStatsMenu::cFEStatsMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mFranchiseGrid = 0;
}

// Has nothing of its own to find in the layout.
void cFEStatsMenu::Init() {
    cFEMenuScreen::Init();
}

// Goes on to the next screen.
bool cFEStatsMenu::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves up in the menu.
bool cFEStatsMenu::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEStatsMenu::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEStatsMenu::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEStatsMenu::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEStatsMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}
