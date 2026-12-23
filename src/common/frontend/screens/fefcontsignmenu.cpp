#include "common/frontend/screens/fefcontsignmenu.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/gamesettings.h"
#include "common/database/playerlists.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feautocomplete.h"
#include "common/frontend/screens/feftopbar.h"

// Has no state of its own.
cFEFContSignMenu::cFEFContSignMenu(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// The first row is for the players picked in the draft who are not signed yet, the second for those
// whose contract has run out: each can be picked only while there are any.
void cFEFContSignMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAccept();
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
    topBar->Get("LEAGUESG", true)->SetVisible(false);
    topBar->Get("LEAGUESG", true)->SetEnabled(false);
    cFESettings::Get()->mData.SetUnk600(0);
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int organization = tables->GetLabelRowWord(0);
    unsigned int team = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    mCell = Get("CELL", true)->AsGridGroup();
    mCell->SetHighlightsRow(true);
    int numRookies = 0;
    int i = 0;
    cPlayerDraft* draft = cSeason::Get()->GetDraft();
    int turn = cSeason::Get()->GetDraftTurns()->Find(team);
    while (draft->GetPick(turn, i)) {
        if (!draft->IsPickSigned(turn, i))
            ++numRookies;
        ++i;
    }
    mCell->SetRowEnabled(0, numRookies != 0);
    int numExpired = 0;
    cPickListOf<int, 250> players;
    ListOrganizationPlayers(&players, organization);
    int count = players.GetCount();
    for (i = 0; i < count; ++i) {
        if (!tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, players[i]))
            ++numExpired;
    }
    mCell->SetRowEnabled(1, numExpired != 0);
    ShowRosterRequirements(organization, Get("REQUIREMENTS", true)->AsGroup());
}

// Runs the command of a row. The last two go on: the computer signs the players who are left, or lets
// them go. Both ask first when a contract has run out.
void cFEFContSignMenu::OnNavBar(int command, int pad) {
    cFEScreenName name;
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    switch (command) {
    case 4:
        if (HasExpiredContract(organization)) {
            AskContinue();
            return;
        }
        cSeason::Get()->Resume(1);
        name = "DONE";
        break;
    case 5:
        if (HasExpiredContract(organization)) {
            AskRelease();
            return;
        }
        cSeason::Get()->Resume(0);
        // Goes on to the screen of the row, as the other rows do.
    case 0:
    case 1:
    case 2:
    case 3:
        name = Get("CELL", true)
                   ->AsGridGroup()
                   ->GetSelectedCell()
                   ->GetType(FEELEMENT_TEXT_BUTTON, true)
                   ->mName;
        break;
    }
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Moves up in the menu.
bool cFEFContSignMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFContSignMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFContSignMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFContSignMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Asks whether to go on although players have no contract yet.
void cFEFContSignMenu::AskContinue() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnContinueAnswer, 0, 18097, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskContinue. When the season waits for the contracts, the computer signs the players
// first.
void cFEFContSignMenu::OnContinueAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        if (cSeason::Get()->mStop == SEASON_STOP_CONTRACTS) {
            AskToFinish(owner);
        } else {
            cFEScreenName name;
            name = "DONE";
            cFEManager::Get()->GoToScreen(name.mText, owner);
        }
        break;
    }
}

// Asks whether to let the players go who have no contract yet.
void cFEFContSignMenu::AskRelease() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnReleaseAnswer, 0, 18500, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskRelease: with yes the players without a contract are released, and the menu is
// left.
void cFEFContSignMenu::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        ReleaseExpiredPlayers(lbl_8061930C->GetLabelRowWord(0));
        cSeason::Get()->Resume(0);
        OnFinished(owner);
        break;
    }
}

// Asks, with the AUTOCOMPLETE screen, to let the game sign the players.
void cFEFContSignMenu::AskToFinish(cFEMenuScreen* screen) {
    ((cFEAutoComplete*)cFEManager::Get()->GetScreen("AUTOCOMPLETE"))
        ->Start(SEASON_STOP_CONTRACTS, screen, OnFinished);
}

// Goes on to the screen that the layout calls DONE.
void cFEFContSignMenu::OnFinished(cFEMenuScreen* screen) {
    cFEScreenName name;
    name = "DONE";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}

// A pick in the menu runs the command with the number of its row.
bool cFEFContSignMenu::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        OnNavBar(row, 0);
        return true;
    }
    return false;
}

// Runs the command of the selected row.
bool cFEFContSignMenu::OnAccept(int pad) {
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}
