#include "common/frontend/screens/fefretirement.h"

#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/febatpitchstats.h"

#include <stdio.h>

// The list begins sorted by the overall rating.
cFEFRetirement::cFEFRetirement(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mCell(0),
      mPlayerInfoBar(0), mBatPitchStats(0), mSortDescending(false), mSortColumn(COLUMN_OVERALL) {}

// Finds the screen's list and the two overlays that describe a player.
void cFEFRetirement::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mBatPitchStats = (cFEBatPitchStats*)cFEManager::Get()->GetScreen("BATPITCHSTATS");
}

// Picks the players who retire: the ones who belong to a club, and of the others those over 24 who
// are at least a bit of a star.
void cFEFRetirement::ListRetired(const cPickList<int>* from, cPickList<int>* retired) {
    cDatabaseTableManager* database = lbl_8061930C;
    int year = GetDayDate(cSeason::Get()->GetCurrentDay()).year;
    retired->Clear();
    for (unsigned int i = 0; i < from->GetCount(); i++) {
        unsigned int player = (*from)[i];
        int isFree = database->GetPlayerTeam(player) == 0;
        int starPower = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
        int age = year
                  - GetDayDate(database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player)).year;
        if (!isFree || (age > 24 && starPower > 1)) {
            retired->Append(player);
            if (retired->GetCount() >= retired->GetCapacity())
                break;
        }
    }
}

// Lists the retired players, the best first, with the club and the level that each one leaves and
// a reason. The rows of the user's own players are lit.
void cFEFRetirement::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings::Get()->mData.mIsRetirement = 1;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->AddAccept(COMMAND_ADVANCE);
    navBar->Add(2, 8218, COMMAND_SORT);
    cDatabaseTableManager* database = lbl_8061930C;
    cPickList<int>* players = cSeason::Get()->GetDraftPlayers();
    int firstDay = database->GetGameDay(0, kTeamLevelMajor);
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    mPlayers.Clear();
    ListRetired(players, &mPlayers);
    SortByBirthYear(&mPlayers, 0);
    SortByOverall(&mPlayers, 1);
    unsigned int count = mPlayers.GetCount() < MAX_ROWS ? mPlayers.GetCount() : MAX_ROWS;
    mPlayers.Rewind();
    mCell->SetRowCount(count, false);
    mCell->Init();
    mCell->SetColumn(mSortColumn);
    for (unsigned int row = 0; row < count; row++) {
        char text[100];
        unsigned short name[100];
        unsigned int player = mPlayers[row];
        int position = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mCell->SetCellText(row, COLUMN_POSITION, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mCell->SetCellText(row, COLUMN_NAME, name, FEELEMENT_TEXT);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", overall);
        mCell->SetCellText(row, COLUMN_OVERALL, text, FEELEMENT_TEXT);
        unsigned int team = database->GetPlayerTeam(player);
        if (team) {
            mCell->SetCellText(row, COLUMN_TEAM, lbl_8061977C->GetText(GetTeamName1IdByKey(team)),
                               FEELEMENT_TEXT);
            if (database->GetOrganization(team) == organization) {
                for (int column = 0; column < mCell->GetColumnCount(); column++)
                    mCell->SetCellSelected(row, column, true);
            }
            int level = GetLeagueLevel(database->ReadLookupIntByKey(TEAM_LEAGUE, team));
            mCell->SetCellText(row, COLUMN_LEVEL, lbl_8061977C->GetText(GetLevelText(level)),
                               FEELEMENT_TEXT_BUTTON);
        } else {
            mCell->SetCellText(row, COLUMN_TEAM, lbl_8061977C->GetText(14472), FEELEMENT_TEXT);
            mCell->SetCellText(row, COLUMN_LEVEL, lbl_8061977C->GetText(6731),
                               FEELEMENT_TEXT_BUTTON);
        }
        int injury = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int injuryDays = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        int age = (firstDay - database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player)) / 365;
        int reason;
        if (injury && injuryDays > 100)
            reason = REASON_INJURY;
        else if (age <= 30 && overall < 0.7f)
            reason = REASON_NO_FUTURE;
        else if (age > 34)
            reason = REASON_AGE;
        else
            reason = REASON_OTHER;
        sprintf(text, "%d", reason);
        mCell->SetCellText(row, COLUMN_REASON, text, FEELEMENT_TEXT);
    }
    mCell->SetHighlighted(true);
    if (mCell->GetRowCount() > 0)
        navBar->Add(3, 6703, COMMAND_PLAYER_INFO);
}

// Notes that the screen is gone, for the pages of the bar with the details.
void cFEFRetirement::OnExit() {
    cFEMenuScreen::OnExit();
    cFESettings::Get()->mData.mIsRetirement = 0;
}

// Keeps the bar with the player's details, while it is open, on the selected player, and shows
// that player's numbers.
void cFEFRetirement::Unk240() {
    if (mCell->GetRowCount() > 0) {
        unsigned int shown = mPlayerInfoBar->GetPlayer2();
        unsigned int player = mPlayers[mCell->GetRow()];
        if (shown && shown != player)
            mPlayerInfoBar->SetPlayer2(player);
        mBatPitchStats->ShowCareer(player, 1);
    }
}

// Moves up in the list of players.
bool cFEFRetirement::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFRetirement::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFRetirement::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFRetirement::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of players, unless the bar with the player's details covers it.
bool cFEFRetirement::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFEFRetirement::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of players, unless the bar with the player's details covers it.
bool cFEFRetirement::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFEFRetirement::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnRightReleased();
    return true;
}

// The pointer picks a player and opens the player's card.
bool cFEFRetirement::Unk258(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        mCell->SetRow(row);
        OnNavBar(COMMAND_PLAYER_INFO, GetId());
    }
    return false;
}

// Sorts the list by the column in use, first one way and then the other, opens or closes the bar
// with the player's details, or leaves for the season that begins.
void cFEFRetirement::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_ADVANCE: {
        cSeason::Get()->Resume(1);
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name, this);
        break;
    }
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, this);
        break;
    }
    case COMMAND_SORT: {
        int column = mCell->GetColumn();
        if (column != mSortColumn) {
            mSortColumn = column;
            mSortDescending = false;
        }
        FrontendAudio::Get()->Play(163);
        mCell->SortRows(mCell->GetColumn(), mSortDescending, &mPlayers);
        mSortDescending = !mSortDescending;
        break;
    }
    case COMMAND_PLAYER_INFO:
        if (mCell->GetRowCount() > 0) {
            int row = mCell->GetRow();
            cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
            unsigned int player;
            if (!mPlayerInfoBar->GetPlayer2()) {
                player = mPlayers[row];
                navBar->Add(3, 14242, COMMAND_PLAYER_INFO);
                navBar->Remove(2);
            } else {
                player = 0;
                navBar->Add(3, 6703, COMMAND_PLAYER_INFO);
                navBar->Add(2, 8218, COMMAND_SORT);
                mCell->SetEnabled(true);
            }
            FrontendAudio::Get()->Play(163);
            mPlayerInfoBar->ShowPlayers(0, player, false, STATS_LAST_YEAR, 0, 0, true, false, true,
                                        false);
            mPlayerInfoBar->ShowArrows(cFEPlayerInfoBar::SIDE_RIGHT, mCell->GetRowCount() > 1);
        }
        break;
    }
}
