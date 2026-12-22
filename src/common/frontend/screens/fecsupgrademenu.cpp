#include "common/frontend/screens/fecsupgrademenu.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFECsUpgradeMenu::cFECsUpgradeMenu(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
    mInfo = 0;
    mCollection = 0;
    mCollection = lbl_8061930C->GetWeightCollection();
}

// Down was let go: the menu stops scrolling.
bool cFECsUpgradeMenu::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFECsUpgradeMenu::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}
