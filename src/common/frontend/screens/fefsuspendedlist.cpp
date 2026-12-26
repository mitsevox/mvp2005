#include "common/frontend/screens/fefsuspendedlist.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/namelist.h"
#include "common/database/playerlists.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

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
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_OPEN_INFO:
        mPlayerInfoBar->SetPlayer2(mPlayers[mCell->GetRow()]);
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        mPlayerInfoBar->SetVisible(true);
        mCell->SetEnabled(false);
        UpdateNavBar();
        break;
    case COMMAND_CLOSE_INFO:
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_NONE, false);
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

// Lists the suspended players of the team: position, name, overall rating and the days that are
// left.
void cFEFSuspendedList::UpdateList() {
    mPlayers[0] = 0;
    cPlayerList<40> players;
    char number[100];
    unsigned short name[100];
    cDatabaseTableManager* tables = lbl_8061930C;
    ListSuspendedPlayers(&players, mTeam);
    mCell->SetRowCount(players.GetCount(), false);
    mCell->Init();
    for (unsigned int i = 0; i < players.GetCount(); ++i) {
        unsigned int player = players[i];
        mPlayers[i] = player;
        mCell->SetCellText(
            i, 0,
            GetPositionName(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player)),
            FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL | FENAME_DROP_FIRST);
        mCell->SetCellText(i, 1, name, FEELEMENT_TEXT);
        float overall = GetPlayerOverall(player, 0);
        sprintf(number, "%f", overall);
        mCell->SetCellText(i, 2, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player));
        mCell->SetCellText(i, 3, number, FEELEMENT_TEXT);
    }
    mCell->SetHighlighted(true);
}

// Fills the card with the selected player: face, position, this year's statistics and the days that
// the suspension still lasts. Without a player the card goes away.
void cFEFSuspendedList::ShowSelectedPlayer() {
    unsigned short name[400];
    char text[400];
    unsigned int player = mPlayers[mCell->GetRow()];
    if (!player) {
        mPortrait->SetVisible(false);
        mPlayerInfo->SetVisible(false);
        return;
    }
    mPortrait->SetVisible(true);
    mPlayerInfo->SetVisible(true);
    cDatabaseTableManager* tables = lbl_8061930C;
    FormatPlayerName(name, player, FENAME_INITIAL | FENAME_DROP_FIRST);
    mPlayerName->SetText(name);
    cOnDemandManager::Get()->LoadFaceByKey(mFace, player);
    mPosition->SetText(
        GetPositionName(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player)));
    float average = 0.0f;
    int statSet = GetLevelStatSet(tables->GetTeamLevel(mTeam), 1);
    if (!tables->IsPitcher(player)) {
        average = tables->GetBattingAverage(BATTING_AVERAGE, player, statSet, ALL_STAT_SPLITS);
        FormatAverage(text, average);
        mAverage->SetText(text);
        Get("AVG", true)->AsGroup()->Get("TEXT", true)->AsText()->SetTextId(6506);
        Get("AVG", true)->AsGroup()->Get("TEXT1", true)->AsText()->SetTextId(6506);
        sprintf(
            text, "%d",
            tables->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, statSet, ALL_STAT_SPLITS));
        mRunsBattedIn->SetText(text);
        Get("RBI", true)->AsGroup()->Get("TEXT", true)->AsText()->SetTextId(6558);
        Get("RBI", true)->AsGroup()->Get("TEXT1", true)->AsText()->SetTextId(6558);
        sprintf(text, "%d",
                tables->GetBattingSplitStat(BATTING_HOME_RUNS, player, statSet, ALL_STAT_SPLITS));
        mHomeRuns->SetText(text);
        Get("HR", true)->AsGroup()->Get("TEXT", true)->AsText()->SetTextId(6507);
        Get("HR", true)->AsGroup()->Get("TEXT1", true)->AsText()->SetTextId(6507);
    } else {
        average = tables->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, statSet);
        FormatEarnedRunAverage(text, average);
        mAverage->SetText(text);
        Get("AVG", true)->AsGroup()->Get("TEXT", true)->AsText()->SetTextId(6509);
        Get("AVG", true)->AsGroup()->Get("TEXT1", true)->AsText()->SetTextId(6509);
        sprintf(
            text, "%d",
            tables->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, statSet, ALL_STAT_SPLITS));
        mRunsBattedIn->SetText(text);
        Get("RBI", true)->AsGroup()->Get("TEXT", true)->AsText()->SetTextId(6521);
        Get("RBI", true)->AsGroup()->Get("TEXT1", true)->AsText()->SetTextId(6521);
        sprintf(text, "%d",
                tables->GetPitchingSplitStat(PITCHING_WALKS, player, statSet, ALL_STAT_SPLITS));
        mHomeRuns->SetText(text);
        Get("HR", true)->AsGroup()->Get("TEXT", true)->AsText()->SetTextId(6522);
        Get("HR", true)->AsGroup()->Get("TEXT1", true)->AsText()->SetTextId(6522);
    }
    sprintf(text, "%d", tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player));
    Get("DLTIMERM", true)->AsText()->SetText(text);
}

// Offers to close the player information bar while it is open, else to open it if there is a
// player.
void cFEFSuspendedList::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    if (mPlayerInfoBar->mVisible) {
        mNavBar->Add(3, 14242, COMMAND_CLOSE_INFO);
    } else if (mPlayers[0]) {
        mNavBar->Add(3, 6703, COMMAND_OPEN_INFO);
    } else {
        mNavBar->Remove(3);
    }
}
