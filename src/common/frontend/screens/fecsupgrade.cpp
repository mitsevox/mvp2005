#include "common/frontend/screens/fecsupgrade.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/ondemandmanager.h"

// Starts with nothing looked up or chosen.
cFECsUpgrade::cFECsUpgrade(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mLevels = 0;
    mInfo = 0;
    mCollection = 0;
    mNavBar = 0;
    mUpgrade = 0;
    mCollection = lbl_8061930C->GetOwnerStadium();
}

// Stops loading pictures.
void cFECsUpgrade::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Leaves the screen or runs one of its three commands.
void cFECsUpgrade::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
    case 2:
    case 3:
        Unk804B2E18(command);
        break;
    }
}

// Picks the selected level of the stadium, or takes the pick back.
void cFECsUpgrade::ToggleLevel() {
    if (mLevels->IsCellSelected(mLevels->GetRow(), 0))
        Unk804B330C();
    else
        Unk804B3424();
    ShowLevel(mLevels->GetRow());
}

// Moves down in the list of levels and shows the one there.
bool cFECsUpgrade::OnDown(int pad) {
    mLevels->OnDown();
    ShowLevel(mLevels->GetRow());
    return true;
}

// Down was let go: the list of levels stops scrolling.
bool cFECsUpgrade::OnDownReleased(int pad) {
    mLevels->OnDownReleased();
    return true;
}

// Moves up in the list of levels and shows the one there.
bool cFECsUpgrade::OnUp(int pad) {
    mLevels->OnUp();
    ShowLevel(mLevels->GetRow());
    return true;
}

// Up was let go: the list of levels stops scrolling.
bool cFECsUpgrade::OnUpReleased(int pad) {
    mLevels->OnUpReleased();
    return true;
}
