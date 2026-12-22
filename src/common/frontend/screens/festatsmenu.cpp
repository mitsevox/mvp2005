#include "common/frontend/screens/festatsmenu.h"

#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/feftopbar.h"

#include <string.h>

// Whether the playoffs are on.
extern "C" int fn_800A2EB4(cSeason* season);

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

// Shows the menu of the franchise. In the playoffs the row of the leaders has another text; in
// spring training the bar at the top shows the team instead of the league.
void cFEStatsMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    Get("TOURNAMENT", true)->SetVisible(false);
    mFranchiseGrid = Get("FRANCHISE", true)->AsGridGroup();
    mFranchiseGrid->SetSkipsDisabled(true);
    if (fn_800A2EB4(cSeason::Get()) == 1) {
        mFranchiseGrid->GetCell(4, 0)->Get("LEADERS", true)->AsTextButton()->SetTextId(14430);
    } else if (cSeason::Get()->IsSpringTraining()) {
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
        topBar->SetVisible(false);
        topBar->ShowTeam();
    }
    mFranchiseGrid->SetVisible(true);
}

// Leaves the screen the way it was entered.
bool cFEStatsMenu::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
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

// Every row's button is named after the screen it opens.
void cFEStatsMenu::GetNextScreen(char* name) {
    strncpy(name, mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
            16);
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEStatsMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}
