#include "common/frontend/screens/fesearchtbs.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fetbplayerinfo.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFESearchTbs::cFESearchTbs(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(0),
      mPlayerInfoBar(0), mPlayerInfo(0), mCell(0), mSpin(0), mSpinList(0), mSortColumn(-1),
      mIsDescending(false) {}

// Offers the leagues to search and lists what they offer, the best players first. From an email,
// the search starts in the league of the player that it is about, with that player selected.
void cFESearchTbs::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfo = (cFETbPlayerInfo*)cFEManager::Get()->GetScreen("TBPLAYERINFO");
    mCell = Get("CELL", true)->AsGridGroup();
    mSpin = Get("SG", true)->AsSpinGroup();
    mSpinList = mSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, false, true, false);
    mSpinList->Clear();
    mSpinList->Add(16310, TEAMS_ALL);
    mSpinList->Add(16311, TEAMS_MAJORS);
    mSpinList->Add(16312, TEAMS_AAA);
    mSpinList->Add(16313, TEAMS_AA);
    mSpinList->Add(23066, TEAMS_A);
    unsigned int player = 0;
    if (cFESettings::Get()->mStamp == FE_STAMP_EMAIL) {
        player = cFESettings::Get()->mData.mEmailPlayer;
        unsigned int team = gDatabase->GetPlayerTeam(player);
        mSpinList->SetIndex(gDatabase->GetTeamLevel(team) + 1);
        ListPlayers();
    } else {
        mSpinList->SelectValue(TEAMS_ALL);
        ListPlayers();
    }
    mSortColumn = COLUMN_RATING;
    mIsDescending = true;
    mCell->SortRows(COLUMN_RATING, true, &mPlayers);
    mIsDescending = !mIsDescending;
    if (player) {
        int count = mPlayers.GetCount();
        for (int i = 0; i < count; i++) {
            if (mPlayers[i] == player) {
                mCell->SetRow(i);
                break;
            }
        }
    }
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Runs the command that was picked on the navigation bar.
void cFESearchTbs::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        GoBack();
        break;
    case COMMAND_TRADE:
        GoToTrade();
        break;
    case COMMAND_SORT:
        SortByColumn();
        break;
    case COMMAND_SHOW_INFO:
        ShowPlayerInfo();
        break;
    case COMMAND_HIDE_INFO:
        HidePlayerInfo();
        break;
    }
}

// Another player was selected: shows that player and what can be done.
void cFESearchTbs::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        ShowSelectedPlayer();
        UpdateNavBar();
    }
}

// Another league was picked: lists its players in the same order as before.
void cFESearchTbs::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mSpin) {
        int column = mCell->GetColumn();
        ListPlayers();
        mCell->SortRows(mSortColumn, !mIsDescending, &mPlayers);
        mCell->SetColumn(column);
        if (!mCell->GetRowCount())
            mCell->SetHighlighted(false);
        ShowSelectedPlayer();
        UpdateNavBar();
    }
}

// Moves up in the list of players.
bool cFESearchTbs::OnUp(int pad) {
    mCell->OnUp();
    return false;
}

// Up was let go: the list of players stops scrolling.
bool cFESearchTbs::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return false;
}

// Moves down in the list of players.
bool cFESearchTbs::OnDown(int pad) {
    mCell->OnDown();
    return false;
}

// Down was let go: the list of players stops scrolling.
bool cFESearchTbs::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return false;
}

// Moves left in the list of players.
bool cFESearchTbs::OnLeft(int pad) {
    mCell->OnLeft();
    return false;
}

// Left was let go: the list of players stops scrolling.
bool cFESearchTbs::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return false;
}

// Moves right in the list of players.
bool cFESearchTbs::OnRight(int pad) {
    mCell->OnRight();
    return false;
}

// Right was let go: the list of players stops scrolling.
bool cFESearchTbs::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return false;
}

// Turns the choice back.
bool cFESearchTbs::OnPrevious(int pad) {
    mSpin->OnPrevious(true);
    return true;
}

// Stops turning the choice back.
bool cFESearchTbs::OnPreviousReleased(int pad) {
    mSpin->OnPreviousReleased();
    return true;
}

// Turns the choice on.
bool cFESearchTbs::OnNext(int pad) {
    mSpin->OnNext(true);
    return true;
}

// Stops turning the choice on.
bool cFESearchTbs::OnNextReleased(int pad) {
    mSpin->OnNextReleased();
    return true;
}

// Leaves the screen.
void cFESearchTbs::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Goes to the screen that the layout calls TRADE, with the selected player.
void cFESearchTbs::GoToTrade() {
    cFEScreenName name;
    unsigned int player = mPlayers[mCell->GetRow()];
    cFESettings::Get()->mData.mUnk60C = player;
    name = "TRADE";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Sorts the players by the selected column, the other way round the second time. Ratings start with
// the best player, the other columns with the first in the alphabet. Players who are equal there
// are in the order of their names, from A to Z when the column goes up and from Z to A when it goes
// down, because the second sort turns equal rows round.
void cFESearchTbs::SortByColumn() {
    FrontendAudio::Get()->Play(157);
    int column = mCell->GetColumn();
    if (column != mSortColumn) {
        mSortColumn = column;
        mIsDescending = column == COLUMN_RATING;
    }
    mCell->SortRows(COLUMN_NAME, !mIsDescending, &mPlayers);
    mCell->SortRows(column, mIsDescending, &mPlayers);
    mIsDescending = !mIsDescending;
    ShowSelectedPlayer();
}

// Shows the selected player in the player information bar, and holds the choice of the league.
void cFESearchTbs::ShowPlayerInfo() {
    FrontendAudio::Get()->Play(157);
    mPlayerInfoBar->SetPlayer2(mPlayers[mCell->GetRow()]);
    UpdateNavBar();
    mSpin->SetEnabled(false);
}

// Closes the player information bar and frees the spinner again.
void cFESearchTbs::HidePlayerInfo() {
    FrontendAudio::Get()->Play(157);
    mPlayerInfoBar->SetPlayer2(0);
    UpdateNavBar();
    mSpin->SetEnabled(true);
}

// Lists up to three players that each team of the picked league would trade away: position, name,
// rating, team and level.
void cFESearchTbs::ListPlayers() {
    unsigned short name[100];
    char text[100];
    cDatabaseTableManager* database = gDatabase;
    mPlayers.Clear();
    cTeamList<130> teams;
    ListTeams(&teams, mSpinList->GetValue() | TEAMS_IN_LEAGUES);
    for (unsigned int i = 0; i < teams.GetCount(); i++) {
        cPlayerList<40> offered;
        ListTradeBlock(&offered, teams[i]);
        unsigned int count = MIN(3, offered.GetCount());
        for (unsigned int j = 0; j < count; j++)
            mPlayers.Append(offered[j]);
    }
    mCell->SetRowCount(mPlayers.GetCount(), false);
    mCell->SetTextCapacity(50);
    mCell->Init();
    for (unsigned int i = 0; i < mPlayers.GetCount(); i++) {
        unsigned int player = mPlayers[i];
        int position = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mCell->SetCellText(i, COLUMN_POSITION, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mCell->SetCellText(i, COLUMN_NAME, name, FEELEMENT_TEXT);
        float rating = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", rating);
        mCell->SetCellText(i, COLUMN_RATING, text, FEELEMENT_TEXT);
        unsigned int team = database->GetPlayerTeam(player);
        database->ReadLookupTextByKey(TEAMTEXT_NAME, team, text);
        mCell->SetCellText(i, COLUMN_TEAM, text, FEELEMENT_TEXT);
        int levelText = GetLevelText(GetLeagueLevel(database->ReadLookupIntByKey(TEAM_LEAGUE, team)));
        mCell->SetCellText(i, COLUMN_LEVEL, gLocale->GetText(levelText), FEELEMENT_TEXT);
    }
    if (mCell->GetRowCount() > 0) {
        mCell->SetHighlighted(true);
        mCell->SetEnabled(true);
        Get("EMPTYMSG", true)->SetVisible(false);
    } else {
        mCell->SetHighlighted(false);
        mCell->SetEnabled(false);
        Get("EMPTYMSG", true)->SetVisible(true);
    }
}

// Shows the selected player in the panel, and in the player information bar while that is open.
void cFESearchTbs::ShowSelectedPlayer() {
    int row = mCell->GetRow();
    unsigned int player = mPlayers.GetCount() ? mPlayers[row] : 0;
    if (mPlayerInfoBar->GetPlayer2())
        mPlayerInfoBar->SetPlayer2(player);
    mPlayerInfo->ShowPlayer(player, true, ALL_STAT_SPLITS, true, false, 0, false);
}

// Offers what can be done with a player of the list, if the search found any.
void cFESearchTbs::UpdateNavBar() {
    if (mPlayers.GetCount()) {
        mNavBar->Add(0, 16, COMMAND_TRADE);
        if (!mPlayerInfoBar->GetPlayer2()) {
            mNavBar->Add(3, 6703, COMMAND_SHOW_INFO);
            mNavBar->Add(2, 8218, COMMAND_SORT);
        } else {
            mNavBar->Add(3, 14242, COMMAND_HIDE_INFO);
            mNavBar->Remove(2);
        }
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
        mNavBar->Remove(2);
    }
}
