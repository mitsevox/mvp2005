#include "common/frontend/screens/feinfomenu.h"

#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/febutton.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

// The menu is found when the screen comes up.
cFEInfoMenu::cFEInfoMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0) {}

// Shows the menu for the part of the year, and the title for it.
void cFEInfoMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    int round = GetPlayoffRound(cFESettings::Get()->mData.mUnk600);
    unsigned int lastGame = lbl_8061930C->CountGames(kTeamLevelMajor) - 1;
    cFEText* title = cFEManager::Get()->GetScreen("TITLETEXT")->Get("TITLE", true)->AsText();
    if (cFESettings::Get()->IsTournament()) {
        mMenu = Get("TOURNAMENT", true)->AsGridGroup();
        Get("FRANCHISE", true)->SetVisible(false);
        Get("SEASON", true)->SetVisible(false);
        mMenu->SetVisible(true);
        title->SetTextId(14427);
        if (round > -1)
            mMenu->SetCellEnabled(0, 0, false);
    } else {
        if (round > -1)
            mMenu = GetPath("FRAME/PLAYOFF/FRANCHISE")->AsGridGroup();
        else
            mMenu = GetPath("FRAME/RS/FRANCHISE")->AsGridGroup();
        Get("SEASON", true)->SetVisible(false);
        Get("TOURNAMENT", true)->SetVisible(false);
        mMenu->SetVisible(true);
        if (round > -1) {
            mMenu->GetCell(0, 0)->Get("STANDINGS", true)->AsTextButton()->SetTextId(10773);
            Get("RS", true)->SetVisible(false);
            Get("PLAYOFF", true)->SetVisible(true);
        } else {
            Get("RS", true)->SetVisible(true);
            Get("PLAYOFF", true)->SetVisible(false);
        }
        if (round == -1) {
            if (lbl_8061930C->IsGamePlayed(lastGame, kTeamLevelMajor)) {
                title->SetTextId(17500);
            } else if (cSeason::Get()->IsSpringTraining()) {
                cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
                topBar->SetVisible(false);
                topBar->ShowTeam();
            }
        } else if (round > -1 && lbl_8061930C->IsGamePlayed(lastGame, kTeamLevelMajor)) {
            title->SetTextId(17501);
        } else {
            title->SetTextId(14423);
        }
        PlaceTitle(title,
                   cFEManager::Get()->GetScreen("TITLETEXT")->Get("UNDERSCORE", true)->AsShape());
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
}

// Back to where the button leads.
bool cFEInfoMenu::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Goes to the screen of the line that is selected.
bool cFEInfoMenu::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves the selection.
bool cFEInfoMenu::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEInfoMenu::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEInfoMenu::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEInfoMenu::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// The pointer picks a line.
bool cFEInfoMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The line is named for its screen. In the playoffs the first one is the tree instead of the
// standings.
void cFEInfoMenu::GetNextScreen(char* name) {
    int round = GetPlayoffRound(cFESettings::Get()->mData.mUnk600);
    if (!cFESettings::Get()->IsTournament() && !mMenu->GetRow() && round > -1)
        strncpy(name, "PLAYOFFTREE", 16);
    else
        strncpy(name, mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}
