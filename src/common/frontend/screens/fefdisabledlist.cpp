#include "common/frontend/screens/fefdisabledlist.h"

#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

#include <ctype.h>
#include <stdio.h>

// The command of the navigation bar.
enum { COMMAND_INFO };

// Starts with nothing looked up or chosen.
cFEFDisabledList::cFEFDisabledList(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mInjuredCount = 0;
    m15DayCount = 0;
    m60DayCount = 0;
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
    mPlayerInfoBar->ShowPlayers(0, 0, true, STATS_THIS_YEAR, 0, 0, false, false, true, false);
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
    ShowList();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Stops loading pictures.
void cFEFDisabledList::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// Asks where the selected player should go: back to the team or to one of the two lists, whichever
// the player's injury and the days left on the list allow. The rows without a player are left alone.
bool cFEFDisabledList::OnAccept(int pad) {
    unsigned short text[400];
    unsigned short name[400];
    unsigned short upperName[400];
    int row = mCell->GetRow();
    if (!mCell->IsCellVisible(row, 2))
        return false;
    unsigned int player = GetPlayer(row);
    cDatabaseTableManager* tables = lbl_8061930C;
    FormatPlayerName(name, player, 0);
    int injuryDays = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
    int length = USTR_strlen(name) + 1;
    for (int i = 0; i < length; ++i) {
        if (name[i] <= 127)
            upperName[i] = toupper(name[i]);
        else
            upperName[i] = name[i];
    }
    int isOnRoster = 1;
    int list = NUM_DISABLED_LISTS;
    for (int j = 0; j < NUM_DISABLED_LISTS; ++j) {
        if (tables->IsDisabledPlayer(mTeam, j, player)) {
            isOnRoster = 0;
            list = j;
        }
    }
    if (isOnRoster) {
        USTR_sprintf(text, lbl_8061977C->GetText(16569), upperName, injuryDays);
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnMoveAnswer, MayLeave, text, 3, -1, 1, lbl_8061977C->GetText(16567),
                   lbl_8061977C->GetText(16568), lbl_8061977C->GetText(9951), 0, 0, false);
        mMoves[0] = MOVE_TO_15_DAYS;
        mMoves[1] = MOVE_TO_60_DAYS;
        mMoves[2] = MOVE_NOWHERE;
        mMoves[3] = MOVE_NOWHERE;
        popup->Open();
    } else {
        int daysLeft =
            tables->GetDisabledDaysLeft(mTeam, list, player, cSeason::Get()->GetCurrentDay());
        int injury = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int injuryLeft = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        if (daysLeft <= 0) {
            if (injury && injuryLeft > 0) {
                USTR_sprintf(text, lbl_8061977C->GetText(16569), upperName, injuryDays);
                cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
                popup->Set(this, OnMoveAnswer, MayLeave, text, 4, -1, 1,
                           lbl_8061977C->GetText(17962), lbl_8061977C->GetText(16567),
                           lbl_8061977C->GetText(16568), lbl_8061977C->GetText(9951), 0, false);
                mMoves[0] = MOVE_TO_TEAM;
                mMoves[1] = MOVE_TO_15_DAYS;
                mMoves[2] = MOVE_TO_60_DAYS;
                mMoves[3] = MOVE_NOWHERE;
                popup->Open();
            } else {
                USTR_sprintf(text, lbl_8061977C->GetText(17963), upperName);
                cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
                popup->Set(this, OnMoveAnswer, MayLeave, text, 2, -1, 1,
                           lbl_8061977C->GetText(17962), lbl_8061977C->GetText(9951), 0, 0, 0,
                           false);
                mMoves[0] = MOVE_TO_TEAM;
                mMoves[1] = MOVE_NOWHERE;
                mMoves[2] = MOVE_NOWHERE;
                mMoves[3] = MOVE_NOWHERE;
                popup->Open();
            }
        } else if (list == DISABLED_LIST_15_DAYS) {
            USTR_sprintf(text, lbl_8061977C->GetText(17964), upperName, daysLeft);
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->Set(this, OnMoveAnswer, MayLeave, text, 2, -1, 1, lbl_8061977C->GetText(16568),
                       lbl_8061977C->GetText(9951), 0, 0, 0, false);
            mMoves[0] = MOVE_TO_60_DAYS;
            mMoves[1] = MOVE_NOWHERE;
            mMoves[2] = MOVE_NOWHERE;
            mMoves[3] = MOVE_NOWHERE;
            popup->Open();
        } else if (daysLeft <= 15) {
            USTR_sprintf(text, lbl_8061977C->GetText(17964), upperName, daysLeft);
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->Set(this, OnMoveAnswer, MayLeave, text, 2, -1, 1, lbl_8061977C->GetText(16567),
                       lbl_8061977C->GetText(9951), 0, 0, 0, false);
            mMoves[0] = MOVE_TO_15_DAYS;
            mMoves[1] = MOVE_NOWHERE;
            mMoves[2] = MOVE_NOWHERE;
            mMoves[3] = MOVE_NOWHERE;
            popup->Open();
        } else {
            USTR_sprintf(text, lbl_8061977C->GetText(17964), upperName, daysLeft);
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->Set(this, OnMoveAnswer, MayLeave, text, 1, -1, 1, lbl_8061977C->GetText(9951), 0,
                       0, 0, 0, false);
            mMoves[0] = MOVE_NOWHERE;
            mMoves[1] = MOVE_NOWHERE;
            mMoves[2] = MOVE_NOWHERE;
            mMoves[3] = MOVE_NOWHERE;
            popup->Open();
        }
    }
    return true;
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

// Opens or closes the bar with all the details of the selected player. While it is open the list
// is off.
void cFEFDisabledList::OnNavBar(int command, int pad) {
    if (command == COMMAND_INFO) {
        if (!mPlayerInfoBar->IsVisible()) {
            int row = mCell->GetRow();
            if (!mCell->IsCellVisible(row, 2))
                return;
            mPlayerInfoBar->SetPlayer2(GetPlayer(row));
            mPlayerInfoBar->SelectSide(1, false);
            mPlayerInfoBar->SetVisible(true);
            mCell->SetEnabled(false);
        } else {
            mPlayerInfoBar->SelectSide(2, false);
            mPlayerInfoBar->SetVisible(false);
            mCell->SetEnabled(true);
        }
        UpdateNavBar();
    }
}

// The pointer selects a player.
bool cFEFDisabledList::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        mCell->SetRow(row);
        ShowSelectedPlayer();
        UpdateNavBar();
        return true;
    }
    return false;
}

// Shows the disabled list of another team.
void cFEFDisabledList::Unk230(int value, int value2) {
    mTeam = value2;
    ShowList();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Lists the injured players who are still on the roster, then those on each of the two disabled
// lists, every part under a title of its own. Returns how many players there are.
int cFEFDisabledList::FillList() {
    cDatabaseTableManager* tables = lbl_8061930C;
    cPlayerList<40> players;
    ListInjuredOnRoster(&players, mTeam);
    unsigned int numInjured = players.GetCount();
    players.First();
    unsigned int num15Day = tables->CountDisabledPlayers(mTeam, DISABLED_LIST_15_DAYS);
    unsigned int num60Day = tables->CountDisabledPlayers(mTeam, DISABLED_LIST_60_DAYS);
    int numPlayers = numInjured + num15Day + num60Day;
    unsigned int i;
    for (i = 0; i < numInjured; ++i)
        mInjured[i] = players[i];
    for (i = 0; i < num15Day; ++i)
        m15DayList[i] = tables->GetDisabledPlayer(mTeam, DISABLED_LIST_15_DAYS, i);
    for (i = 0; i < num60Day; ++i)
        m60DayList[i] = tables->GetDisabledPlayer(mTeam, DISABLED_LIST_60_DAYS, i);
    int numRows = 3;
    numRows += numInjured ? numInjured : 1;
    numRows += num15Day ? num15Day : 1;
    numRows += num60Day ? num60Day : 1;
    mCell->SetRowCount(numRows, false);
    mCell->Init();
    DisableRow(0, 13051);
    int row = FillRows(1, mInjured, numInjured) + 1;
    DisableRow(row, 16403);
    ++row;
    row += FillRows(row, m15DayList, num15Day);
    DisableRow(row, 16404);
    FillRows(row + 1, m60DayList, num60Day);
    mInjuredCount = numInjured;
    m15DayCount = num15Day;
    m60DayCount = num60Day;
    return numPlayers;
}

// Makes a row the title of a part of the list. It shows only the text and cannot be selected.
void cFEFDisabledList::DisableRow(int row, int textId) {
    mCell->SetCellVisible(row, 2, false);
    mCell->SetCellText(row, 5, lbl_8061977C->GetText(textId), FEELEMENT_TEXT_BUTTON);
    mCell->SetRowEnabled(row, false);
}

// Fills rows of the list with players: position, name, rating, how long the injury lasts and how
// long the player has to stay on the list. A part without players has one row that says so. Every
// pass turns on the first of the rows and not the player's own. Returns how many rows were used.
int cFEFDisabledList::FillRows(int row, const int* players, int count) {
    char number[400];
    unsigned short text[400];
    if (count == 0) {
        mCell->SetCellVisible(row, 2, false);
        mCell->SetCellText(row, 0, lbl_8061977C->GetText(16346), FEELEMENT_TEXT_BUTTON);
        return 1;
    }
    cDatabaseTableManager* tables = lbl_8061930C;
    for (int i = 0; i < count; ++i) {
        mCell->SetCellVisible(row + i, 2, true);
        mCell->SetRowEnabled(row, true);
        unsigned int player = players[i];
        USTR_frombytes(text, (const unsigned char*)GetPositionName(tables->ReadAuxiliaryIntByKey(
                                 PLAYERATTRIB_PRIMARY_POSITION, player)));
        mCell->SetCellText(row + i, 0, text, FEELEMENT_TEXT_BUTTON);
        FormatPlayerName(text, player, FENAME_INITIAL | FENAME_DROP_FIRST);
        mCell->SetCellText(row + i, 1, text, FEELEMENT_TEXT_BUTTON);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(number, "%f", overall);
        mCell->SetCellText(row + i, 2, number, FEELEMENT_TEXT);
        sprintf(number, "%d", tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player));
        mCell->SetCellText(row + i, 3, number, FEELEMENT_TEXT_BUTTON);
        if (tables->IsDisabledPlayer(mTeam, DISABLED_LIST_15_DAYS, player)) {
            sprintf(number, "%d",
                    tables->GetDisabledDaysLeft(mTeam, DISABLED_LIST_15_DAYS, player,
                                                cSeason::Get()->GetCurrentDay()));
            mCell->SetCellText(row + i, 4, number, FEELEMENT_TEXT_BUTTON);
        } else if (tables->IsDisabledPlayer(mTeam, DISABLED_LIST_60_DAYS, player)) {
            sprintf(number, "%d",
                    tables->GetDisabledDaysLeft(mTeam, DISABLED_LIST_60_DAYS, player,
                                                cSeason::Get()->GetCurrentDay()));
            mCell->SetCellText(row + i, 4, number, FEELEMENT_TEXT_BUTTON);
        } else {
            mCell->SetCellText(row + i, 4, "-", FEELEMENT_TEXT_BUTTON);
        }
    }
    return count;
}

// Fills the list. Without any players the card and the buttons go away.
void cFEFDisabledList::ShowList() {
    int numPlayers = FillList();
    mPortrait->SetVisible(numPlayers > 0);
    mPlayerInfo->SetVisible(numPlayers > 0);
    if (numPlayers == 0) {
        cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
        navBar->Remove(0);
        navBar->Remove(3);
    }
    mCell->SetHighlightsRow(true);
    mCell->SetHighlighted(true);
}

// Fills the card with the selected player: face, position, injury, this year's statistics and the
// days left on the list. A row without a player hides it.
void cFEFDisabledList::ShowSelectedPlayer() {
    unsigned short name[400];
    char text[400];
    int row = mCell->GetRow();
    if (!mCell->IsCellVisible(row, 2)) {
        mPortrait->SetVisible(false);
        mPlayerInfo->SetVisible(false);
        return;
    }
    mPortrait->SetVisible(true);
    mPlayerInfo->SetVisible(true);
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int player = GetPlayer(row);
    FormatPlayerName(name, player, FENAME_INITIAL | FENAME_DROP_FIRST);
    mPlayerName->SetText(name);
    cOnDemandManager::Get()->LoadFaceByKey(mFace, player);
    mPosition->SetText(
        GetPositionName(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player)));
    float average = 0.0f;
    int injury = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
    if (injury == 0)
        mInjury->SetText("");
    else
        mInjury->SetText(lbl_8061977C->GetText(GetInjuryTextId(injury)));
    sprintf(text, "%d Days", tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player));
    mInjuryTime->SetText(text);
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
    if (!tables->IsDisabledPlayer(mTeam, DISABLED_LIST_15_DAYS, player) &&
        !tables->IsDisabledPlayer(mTeam, DISABLED_LIST_60_DAYS, player)) {
        mListTime->SetVisible(false);
        mListTimeLeft->SetVisible(false);
    } else {
        int daysLeft;
        if (tables->IsDisabledPlayer(mTeam, DISABLED_LIST_15_DAYS, player))
            daysLeft = tables->GetDisabledDaysLeft(mTeam, DISABLED_LIST_15_DAYS, player,
                                                   cSeason::Get()->GetCurrentDay());
        else
            daysLeft = tables->GetDisabledDaysLeft(mTeam, DISABLED_LIST_60_DAYS, player,
                                                   cSeason::Get()->GetCurrentDay());
        sprintf(text, "%d Days", daysLeft);
        mListTimeLeft->SetText(text);
        mListTime->SetVisible(true);
        mListTimeLeft->SetVisible(true);
    }
}

// While the bar with the details is open its button closes it. Otherwise a row with a player offers
// the moves and the details.
void cFEFDisabledList::UpdateNavBar() {
    if (mPlayerInfoBar->IsVisible()) {
        mNavBar->Remove(0);
        mNavBar->Add(3, 14242, COMMAND_INFO);
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
        int row = mCell->GetRow();
        if (mCell->IsCellVisible(row, 2)) {
            mNavBar->Add(0, 16);
            mNavBar->Add(3, 6703, COMMAND_INFO);
        }
    }
    mNavBar->AddBack();
}

// The player in a row. Each part of the list starts after a title, and has a row even when nobody is
// in it. It is right only for rows with a player, which the callers check first: for the first title
// it reads in front of the injured players, and each part takes in the row behind its last.
unsigned int cFEFDisabledList::GetPlayer(int row) {
    unsigned int player = 0;
    int isFound = 0;
    int numInjured = Max(mInjuredCount, 1);
    int num15Day = Max(m15DayCount, 1);
    int num60Day = Max(m60DayCount, 1);
    --row;
    if (row <= numInjured) {
        player = mInjured[row];
        isFound = 1;
    }
    row -= numInjured;
    --row;
    if (!isFound && row <= num15Day) {
        player = m15DayList[row];
        isFound = 1;
    }
    row -= num15Day;
    --row;
    if (!isFound && row <= num60Day) {
        player = m60DayList[row];
        isFound = 1;
    }
    return isFound ? player : 0;
}

// The user picked a move for the selected player: makes it and shows the lists again.
void cFEFDisabledList::OnMoveAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDisabledList* screen = (cFEFDisabledList*)owner;
    unsigned int player = screen->GetPlayer(screen->mCell->GetRow());
    switch (screen->mMoves[choice]) {
    case MOVE_TO_TEAM:
        screen->MoveToTeam(player);
        break;
    case MOVE_TO_15_DAYS:
        screen->MoveToList(player, DISABLED_LIST_15_DAYS);
        break;
    case MOVE_TO_60_DAYS:
        screen->MoveToList(player, DISABLED_LIST_60_DAYS);
        break;
    }
    screen->ShowList();
    screen->ShowSelectedPlayer();
    screen->UpdateNavBar();
}

// Always true.
bool cFEFDisabledList::MayLeave() {
    return true;
}

// Takes a player off the disabled list and back to the team, unless the roster is full.
void cFEFDisabledList::MoveToTeam(unsigned int player) {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (tables->CountTeamPlayers(mTeam) > 24) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnMoveAnswer, MayLeave, lbl_8061977C->GetText(17966), 1, -1, 1,
                   lbl_8061977C->GetText(9950), 0, 0, 0, 0, false);
        mMoves[0] = MOVE_NOWHERE;
        mMoves[1] = MOVE_NOWHERE;
        mMoves[2] = MOVE_NOWHERE;
        mMoves[3] = MOVE_NOWHERE;
        popup->Open();
    } else {
        for (int list = 0; list < NUM_DISABLED_LISTS; ++list) {
            if (tables->IsDisabledPlayer(mTeam, list, player)) {
                tables->RemoveDisabledPlayer(mTeam, list, player);
                tables->AddTeamPlayer(mTeam, player);
                break;
            }
        }
    }
}

// Puts a player on one of the disabled lists, unless it is full. The days on the shorter list count
// for the longer one.
void cFEFDisabledList::MoveToList(unsigned int player, int list) {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (tables->CountDisabledPlayers(mTeam, list) > 1 &&
        !tables->IsDisabledPlayer(mTeam, list, player)) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnMoveAnswer, MayLeave, lbl_8061977C->GetText(17967), 1, -1, 1,
                   lbl_8061977C->GetText(9950), 0, 0, 0, 0, false);
        mMoves[0] = MOVE_NOWHERE;
        mMoves[1] = MOVE_NOWHERE;
        mMoves[2] = MOVE_NOWHERE;
        mMoves[3] = MOVE_NOWHERE;
        popup->Open();
    } else {
        int wasDisabled = 0;
        int daysServed = 0;
        for (int i = 0; i < NUM_DISABLED_LISTS; ++i) {
            if (tables->IsDisabledPlayer(mTeam, i, player)) {
                if (i == DISABLED_LIST_15_DAYS && list == DISABLED_LIST_60_DAYS)
                    daysServed =
                        15 - tables->GetDisabledDaysLeft(mTeam, DISABLED_LIST_15_DAYS, player,
                                                         cSeason::Get()->GetCurrentDay());
                tables->RemoveDisabledPlayer(mTeam, i, player);
                wasDisabled = 1;
                break;
            }
        }
        if (!wasDisabled)
            tables->RemoveTeamPlayer(mTeam, player);
        tables->AddDisabledPlayer(mTeam, list, player,
                                  cSeason::Get()->GetCurrentDay() - daysServed);
    }
}
