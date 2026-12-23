#include "common/frontend/screens/fefteammanage.h"

#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFTeamManage::cFEFTeamManage(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mFranchiseGrid = 0;
}

// A franchise and a single season have their own rows. The first row can be picked only in the regular
// season and in spring training, and it and the third only while the rosters may be changed.
void cFEFTeamManage::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    if (cSeason::Get()->IsSpringTraining()) {
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
        topBar->SetVisible(false);
        topBar->ShowTeam();
    }
    bool allowsFirst = true;
    bool allowsThird = true;
    if (cFESettings::Get()->IsFranchise()) {
        mFranchiseGrid = Get("FRANCHISE", true)->AsGridGroup();
        Get("SEASON", true)->SetVisible(false);
    } else {
        mFranchiseGrid = Get("SEASON", true)->AsGridGroup();
        Get("FRANCHISE", true)->SetVisible(false);
    }
    mFranchiseGrid->SetVisible(true);
    if (!cSeason::Get()->IsRegularSeason() && !cSeason::Get()->IsSpringTraining())
        allowsFirst = false;
    if (!AreRosterMovesAllowed()) {
        allowsFirst = false;
        allowsThird = false;
    }
    if (!allowsFirst) {
        mFranchiseGrid->SetCellEnabled(0, 0, false);
        mFranchiseGrid->SetRow(1);
    }
    if (!allowsThird)
        mFranchiseGrid->SetCellEnabled(2, 0, false);
}

// Leaves the screen the way it was entered.
bool cFEFTeamManage::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Goes on to the next screen.
bool cFEFTeamManage::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves down in the menu.
bool cFEFTeamManage::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFTeamManage::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFTeamManage::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFTeamManage::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEFTeamManage::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Every row's button is named after the screen it opens.
void cFEFTeamManage::GetNextScreen(char* name) {
    strncpy(name, mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
            16);
}
