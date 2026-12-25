#include "common/frontend/screens/fefsuspendedlist.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"

// Has no state of its own.
cFEFSuspendedList::cFEFSuspendedList(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Finds the parts of the layout and lists the suspended players.
void cFEFSuspendedList::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, true, STATS_THIS_YEAR, 0, 0, false, false, true, false);
    mCell = GetPath("LIST/CELL")->AsGridGroup();
    mPortrait = Get("PORTRAIT", true)->AsGroup();
    mPlayerInfo = Get("PLAYERINFO", true)->AsGroup();
    cFEGroup* stats = mPlayerInfo->Get("STATS", true)->AsGroup();
    mFace = mPortrait->Get("FACE", true)->AsShape();
    mPlayerName = mPlayerInfo->Get("PLAYERNAME", true)->AsText();
    mPosition = mPlayerInfo->Get("POSITION", true)->AsText();
    mAverage = stats->Get("AVGVAL", true)->AsText();
    mRunsBattedIn = stats->Get("RBIVAL", true)->AsText();
    mHomeRuns = stats->Get("HRVAL", true)->AsText();
    mTeam = cFESettings::Get()->mData.GetUnk600Payload();
    UpdateList();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Goes back, or opens and closes the player information bar.
void cFEFSuspendedList::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
        mPlayerInfoBar->SetPlayer2(mUnk138[mCell->GetRow()]);
        mPlayerInfoBar->SelectSide(1, false);
        mPlayerInfoBar->SetVisible(true);
        mCell->SetEnabled(false);
        UpdateNavBar();
        break;
    case 2:
        mPlayerInfoBar->SelectSide(2, false);
        mPlayerInfoBar->SetVisible(false);
        mCell->SetEnabled(true);
        UpdateNavBar();
        break;
    }
}

// Shows the suspended players of another team.
void cFEFSuspendedList::Unk230(int value, int value2) {
    mTeam = value2;
    UpdateList();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Moves up in the list of players.
bool cFEFSuspendedList::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFSuspendedList::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFSuspendedList::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFSuspendedList::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Another player was selected: shows the card.
void cFEFSuspendedList::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Offers to close the player information bar while it is open, else to open it if there is a
// player.
void cFEFSuspendedList::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    if (mPlayerInfoBar->mVisible) {
        mNavBar->Add(3, 14242, 2);
    } else if (mUnk138[0]) {
        mNavBar->Add(3, 6703, 1);
    } else {
        mNavBar->Remove(3);
    }
}
