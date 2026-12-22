#include "common/frontend/screens/fecsupgrademenu.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepictureloader.h"

// Starts with nothing looked up or chosen.
cFECsUpgradeMenu::cFECsUpgradeMenu(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
    mInfo = 0;
    mCollection = 0;
    mCollection = lbl_8061930C->GetWeightCollection();
}

// Makes room for nine pictures and finds the menu and the details next to it.
void cFECsUpgradeMenu::Init() {
    cFEMenuScreen::Init();
    cFEPictureLoader::Get()->SetSlotCount(9);
    mMenu = Get("MENU", true)->AsGridGroup();
    mInfo = Get("INFO", true)->AsGroup();
}

// Shows the first part. The navigation bar offers the back button and the one that opens a part.
void cFECsUpgradeMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    ShowPart(0);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->Add(0, 16, 1);
}

// Stops loading pictures.
void cFECsUpgradeMenu::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}

// Moves down in the menu and shows the part there.
bool cFECsUpgradeMenu::OnDown(int pad) {
    mMenu->OnDown();
    ShowPart(mMenu->GetRow());
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFECsUpgradeMenu::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Moves up in the menu and shows the part there.
bool cFECsUpgradeMenu::OnUp(int pad) {
    mMenu->OnUp();
    ShowPart(mMenu->GetRow());
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFECsUpgradeMenu::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}
