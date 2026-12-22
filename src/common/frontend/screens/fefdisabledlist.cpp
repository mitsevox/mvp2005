#include "common/frontend/screens/fefdisabledlist.h"

#include "common/database/databaselocale.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ondemandmanager.h"

// Starts with nothing looked up or chosen.
cFEFDisabledList::cFEFDisabledList(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk138 = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mCell = 0;
    mPortrait = 0;
    mPlayerInfo = 0;
    mFace = 0;
    mPlayerName = 0;
    mPosition = 0;
    mAverage = 0;
    mRunsBattedIn = 0;
    mHomeRuns = 0;
    mInjury = 0;
    mInjuryTime = 0;
    mListTime = 0;
    mListTimeLeft = 0;
    mPlayerInfoBar = 0;
    mNavBar = 0;
}

// Makes room for nine pictures of players.
void cFEFDisabledList::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Finds the parts of the card and shows the user's disabled list.
void cFEFDisabledList::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, 1, 1, 0, 0, 0, 0, 1, 0);
    cFEGroup* list = Get("DISABLEDLIST", true)->AsGroup();
    mPortrait = Get("PORTRAIT", true)->AsGroup();
    mPlayerInfo = Get("PLAYERINFO", true)->AsGroup();
    cFEGroup* stats = mPlayerInfo->Get("STATS", true)->AsGroup();
    mCell = list->Get("CELL", true)->AsGridGroup();
    mFace = mPortrait->Get("FACE", true)->AsShape();
    mPlayerName = mPlayerInfo->Get("PLAYERNAME", true)->AsText();
    mPosition = mPlayerInfo->Get("POSITION", true)->AsText();
    mAverage = stats->Get("AVGVAL", true)->AsText();
    mRunsBattedIn = stats->Get("RBIVAL", true)->AsText();
    mHomeRuns = stats->Get("HRVAL", true)->AsText();
    mInjury = mPlayerInfo->Get("INJURYDESC", true)->AsText();
    mInjuryTime = mPlayerInfo->Get("INJURYTIMERM", true)->AsText();
    mListTime = mPlayerInfo->Get("DLTIME", true)->AsText();
    mListTimeLeft = mPlayerInfo->Get("DLTIMERM", true)->AsText();
    mTeam = cFESettings::Get()->mData.GetUnk600Payload();
    Unk8045C79C();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Stops loading pictures.
void cFEFDisabledList::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// Goes on to the next screen.
bool cFEFDisabledList::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves up in the list of players. When the first player is reached, the heading above them is
// scrolled into view first.
bool cFEFDisabledList::OnUp(int pad) {
    mCell->OnUp();
    if (mCell->GetRow() == 1) {
        mCell->SetRowEnabled(0, true);
        mCell->SetRow(0);
        mCell->SetRowEnabled(0, false);
        mCell->SetRow(1);
    }
    UpdateNavBar();
    ShowSelectedPlayer();
    return true;
}

// Moves down in the list of players and shows the one there.
bool cFEFDisabledList::OnDown(int pad) {
    mCell->OnDown();
    UpdateNavBar();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFDisabledList::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFDisabledList::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer selects a player.
bool cFEFDisabledList::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        mCell->SetRow(column);
        ShowSelectedPlayer();
        UpdateNavBar();
        return true;
    }
    return false;
}

// Shows the disabled list of another team.
void cFEFDisabledList::Unk230(int value, int value2) {
    mTeam = value2;
    Unk8045C79C();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Turns a player's row off and says why.
void cFEFDisabledList::DisableRow(int row, int textId) {
    mCell->SetCellVisible(row, 2, false);
    mCell->SetCellText(row, 5, lbl_8061977C->GetText(textId), FEELEMENT_TEXT_BUTTON);
    mCell->SetRowEnabled(row, false);
}

// Always true.
bool cFEFDisabledList::Unk8045D5A8() {
    return true;
}
