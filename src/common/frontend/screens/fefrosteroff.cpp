#include "common/frontend/screens/fefrosteroff.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

// The screen that the accept button goes on to.
extern const char* sNextScreen;

// Has no state of its own.
cFEFRosterOff::cFEFRosterOff(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Shows what the roster still needs before the season goes on.
void cFEFRosterOff::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(4);
    mNavBar->AddAccept();
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
    topBar->Get("LEAGUESG", true)->SetVisible(false);
    topBar->Get("LEAGUESG", true)->SetEnabled(false);
    mCell = Get("CELL", true)->AsGridGroup();
    mCell->SetHighlightsRow(true);
    if (cFESettings::Get()->mStamp == FE_STAMP_CONTSIGNMENU)
        sNextScreen = "CONTRACTS";
    if (cFESettings::Get()->mStamp == FE_STAMP_FREE_AGENTS)
        sNextScreen = "FREEAGENT";
    ShowRosterRequirements(lbl_8061930C->GetLabelRowWord(0), Get("REQUIREMENTS", true)->AsGroup());
}

// Opens a screen. The command after the menu's own goes back to the contracts or the free agents.
void cFEFRosterOff::OnNavBar(int command, int pad) {
    cFEScreenName name;
    if (command == 4)
        name = sNextScreen;
    else
        name = Get("CELL", true)
                   ->AsGridGroup()
                   ->GetSelectedCell()
                   ->GetType(FEELEMENT_TEXT_BUTTON, true)
                   ->mName;
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Moves up in the menu.
bool cFEFRosterOff::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFRosterOff::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFRosterOff::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFRosterOff::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFRosterOff::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

// Runs the command of the selected row.
bool cFEFRosterOff::OnAccept(int pad) {
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}
