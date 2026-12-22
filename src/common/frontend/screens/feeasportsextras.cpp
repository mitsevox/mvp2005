#include "common/frontend/screens/feeasportsextras.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Starts with nothing looked up or chosen.
cFEEaSportsExtras::cFEEaSportsExtras(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGoingBack = false;
}

// The navigation bar offers the back button and the accept button.
void cFEEaSportsExtras::OnEnter() {
    cFEMenuScreen::OnEnter();
    mGoingBack = false;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
}

// Moves up in the menu.
bool cFEEaSportsExtras::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEEaSportsExtras::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEEaSportsExtras::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEEaSportsExtras::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Goes back.
bool cFEEaSportsExtras::OnBack(int pad) {
    mGoingBack = true;
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEEaSportsExtras::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}
