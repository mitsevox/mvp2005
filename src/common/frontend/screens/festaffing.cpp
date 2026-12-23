#include "common/frontend/screens/festaffing.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEStaffing::cFEStaffing(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFEStaffing::~cFEStaffing() {}

// Starts at the first position when the staff is hired.
void cFEStaffing::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->AddAccept(1);
    mCell = Get("CELL", true)->AsGridGroup();
    cFESettings::Get()->mData.mContractPosition = 0;
}

// Moves up in the menu.
bool cFEStaffing::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEStaffing::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEStaffing::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEStaffing::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer runs command 1 of the navigation bar.
bool cFEStaffing::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(1, 0);
    return true;
}

// Leaves, or opens the screen of the selected row.
void cFEStaffing::OnNavBar(int command, int pad) {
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
void cFEStaffing::GetNextScreen(char* name) {
    strncpy(name, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}
