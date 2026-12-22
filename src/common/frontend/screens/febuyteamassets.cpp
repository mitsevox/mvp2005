#include "common/frontend/screens/febuyteamassets.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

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

// Shows the ballpark's upgrades. The last row of the grid is only there once the stadium cannot be
// upgraded any more.
void cFEBuyTeamAssets::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->AddAccept(1);
    mGrid = Get("CELL", true)->AsGridGroup();
    if (lbl_8061930C->GetOwnerStadium()->IsFullyUpgraded()) {
        GetPath("MAINGROUP/FRAME/EXTENDED")->SetVisible(true);
        GetPath("MAINGROUP/FRAME/NORMAL")->SetVisible(false);
    } else {
        mGrid->SetRowCount(mGrid->GetCellRowCount() - 1, false);
        GetPath("MAINGROUP/FRAME/EXTENDED")->SetVisible(false);
        GetPath("MAINGROUP/FRAME/NORMAL")->SetVisible(true);
    }
}

// Leaves, or opens the screen the selected button is named after.
void cFEBuyTeamAssets::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
        name = mGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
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
