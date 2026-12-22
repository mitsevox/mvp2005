#include "common/frontend/screens/fefownerbox.h"

#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feutil.h"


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

// The navigation bar offers the back button and the accept button. The fourth entry of the menu is
// closed during spring training.
void cFEFOwnerBox::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->AddAccept(1);
    if (cSeason::Get()->IsSpringTraining())
        mMenu->SetCellEnabled(3, 0, false);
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
