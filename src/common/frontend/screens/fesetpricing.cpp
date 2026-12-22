#include "common/frontend/screens/fesetpricing.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFESetPricing::cFESetPricing(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFESetPricing::~cFESetPricing() {}

// The navigation bar offers the back button and the accept button.
void cFESetPricing::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->AddAccept(1);
    mCell = Get("CELL", true)->AsGridGroup();
}

// Has nothing of its own to do each frame.
void cFESetPricing::Update() {
    cFEMenuScreen::Update();
}

// Moves up in the menu.
bool cFESetPricing::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFESetPricing::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFESetPricing::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFESetPricing::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer runs command 1 of the navigation bar.
bool cFESetPricing::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(1, 0);
    return true;
}

// Leaves, or opens the screen of the selected row.
void cFESetPricing::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
        GetNextScreen(name.mText);
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
}

// Every row's button is named after the screen it opens.
void cFESetPricing::GetNextScreen(char* name) {
    strncpy(name, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}
