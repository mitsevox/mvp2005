#include "common/frontend/screens/feplayerstats.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/febatpitchstats.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

namespace {
// A column of the table.
struct cStatColumn {
    int mTitle;
    bool mIsDescending; // the highest number comes first
    int mInMinors;     // the statistic is kept below the majors too
};

// The columns of each kind of statistics. The first is the number of the player's shirt.
const cStatColumn sBattingStatColumns[] = {
    {15213, false, 1},
    {6518, false, 1},
    {6542, true, 1},
    {6557, true, 1},
    {6532, true, 1},
    {6506, true, 1},
    {6507, true, 1},
    {6558, true, 1},
    {6550, true, 1},
    {6533, true, 0},
    {6534, true, 0},
    {6535, true, 0},
    {6521, true, 0},
    {6522, true, 0},
    {6528, true, 0},
    {6559, true, 0},
    {6560, true, 0},
    {6561, true, 0},
    {6536, true, 0},
    {6540, true, 0},
    {6541, true, 0},
    {6537, true, 0}
};
const cStatColumn sPitchingStatColumns[] = {
    {15213, false, 1},
    {6518, false, 1},
    {14412, true, 1},
    {6525, true, 1},
    {6509, false, 1},
    {6500, true, 1},
    {6501, true, 1},
    {6502, true, 1},
    {6519, true, 1},
    {6526, true, 0},
    {6539, true, 0},
    {6523, true, 0},
    {6524, true, 0},
    {6550, true, 0},
    {6563, true, 0},
    {6521, true, 1},
    {6565, true, 1},
    {6522, true, 1},
    {6564, true, 1},
    {6528, true, 0},
    {6529, true, 0},
    {6559, true, 0},
    {6560, true, 0},
    {6531, true, 0},
    {6532, true, 0},
    {6566, true, 0},
    {6533, true, 0},
    {6534, true, 0},
    {6507, true, 0},
    {6535, true, 0},
    {6557, true, 0},
    {6520, false, 0},
    {6536, true, 0},
    {6540, false, 0},
    {6541, false, 0},
    {6537, false, 0},
    {6538, false, 0}
};
const cStatColumn sFieldingStatColumns[] = {
    {15213, false, 1},
    {6518, false, 1},
    {6542, true, 1},
    {6543, true, 1},
    {6544, true, 1},
    {6545, true, 1},
    {6552, true, 1},
    {6510, true, 1}
};
const cStatColumn sBaserunningStatColumns[] = {
    {15213, false, 1},
    {6518, false, 1},
    {6508, true, 1},
    {6547, true, 0},
    {6549, true, 0}
};
}  // namespace

// Starts with nothing looked up or chosen.
cFEPlayerStats::cFEPlayerStats(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mBatPitchStats = 0;
    mPlayerInfoBar = 0;
    mNavBar = 0;
    mStatLevel = kTeamLevelMajor;
    mSortedColumn = -1;
    mIsUsualOrder = false;
}

// Looks up the bar with the player's details.
void cFEPlayerStats::Init() {
    cFEMenuScreen::Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Shows the statistics that the stamp asks for, and first those of the user's club. In a franchise
// the league can only be changed during the regular season.
void cFEPlayerStats::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings* settings = cFESettings::Get();
    mHasTwoYears = settings->IsFranchise();
    mIsFranchise = settings->IsFranchise();
    int stamp = settings->mStamp;
    if (stamp == FE_STAMP_BATTING_STATS)
        mKind = KIND_BATTING;
    else if (stamp == FE_STAMP_PITCHING_STATS)
        mKind = KIND_PITCHING;
    else if (stamp == FE_STAMP_FIELDING_STATS)
        mKind = KIND_FIELDING;
    else if (stamp == FE_STAMP_BASERUNNING_STATS)
        mKind = KIND_BASERUNNING;
    else
        mKind = KIND_BATTING;
    mStatsPage = 0;
    mCell = Get("CELL", true)->AsGridGroup();
    mTeamSpin = Get("TEAMSG", true)->AsSpinGroup();
    mTeamLogos = mTeamSpin->GetType(FEELEMENT_SHAPE_LIST, true)->AsShapeList();
    mTeamNames = mTeamSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    mTeamPlayerInfo = cFEManager::Get()->GetScreen("TBPLAYERINFO");
    mBatPitchStats = (cFEBatPitchStats*)cFEManager::Get()->GetScreen("BATPITCHSTATS");
    mTeamNames->SetUnk20(1);
    mTeamLogos->SetUnk20(1);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    mNavBar = navBar;
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->Add(3, 6703, COMMAND_SHOW_PLAYER);
    mNavBar->Add(0, 8218, COMMAND_SORT);
    mLeagueList->Clear();
    mLeagueList->Add(16311, kTeamLevelMajor);
    mLeagueList->Add(16312, kTeamLevelAAA);
    mLeagueList->Add(16313, kTeamLevelAA);
    mLeagueList->Add(23066, kTeamLevelA);
    mTeamLogos->SetExtraTeams(false);
    mTeamNames->SetExtraTeams(false);
    int level = kTeamLevelMajor;
    if (cFESettings::Get()->IsFranchise())
        level = cFESettings::Get()->mData.mUnk600;
    int title = 5000;
    mLeagueList->SelectValue(level);
    OnLeagueChanged();
    switch (mKind) {
    case KIND_BATTING:
        title = 8200;
        break;
    case KIND_PITCHING:
        title = 5000;
        break;
    case KIND_FIELDING:
        title = 8265;
        break;
    case KIND_BASERUNNING:
        title = 8260;
        break;
    }
    cFEGroup* slide = Get("TITLESLIDE", true)->AsGroup();
    slide->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextId(title);
    PlaceTitle(slide->GetType(FEELEMENT_TEXT, true)->AsText(),
               slide->GetType(FEELEMENT_SHAPE, true)->AsShape());
    ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->HideTeam();
    if (cFESettings::Get()->IsFranchise() == true) {
        cFESettings::Get()->mData.SetUnk600(kTeamLevelMajor);
        mLeagueSpin->SetArrowsVisible(!cSeason::Get()->IsSpringTraining() &&
                                      !cSeason::Get()->IsPlayoffs());
        mLeagueSpin->SetEnabled(!cSeason::Get()->IsSpringTraining() &&
                                !cSeason::Get()->IsPlayoffs());
    }
    cDatabaseTableManager* database = gDatabase;
    if (database->CountLabelRows() != 0) {
        unsigned int team = GetAffiliate(database->GetLabelRowWord(0), level);
        if (GetPlayoffRound(level) >= PLAYOFF_ROUND_DIVISION) {
            unsigned int teams[MAX_PLAYOFF_TEAMS];
            if (!IsTeamListed(teams, ListPlayoffTeams(teams, level), team))
                team = mTeamLogos->GetTeamKeyAt(0);
        }
        mTeamLogos->SelectTeam(team, false);
        mTeamNames->SelectTeam(team, false);
    } else {
        unsigned int team = cFESettings::GetUserTeamKey();
        mLeagueList->SelectValue(database->GetTeamLevel(team));
        OnLeagueChanged();
        mTeamLogos->SelectTeam(team, false);
        mTeamNames->SelectTeam(team, false);
    }
    UpdateTitle();
    OnTeamChanged();
    mCell->SortRows(1, true, mPlayers);
    mCell->SortRows(mCell->GetColumn(), false, mPlayers);
    ShowSelectedPlayer();
}

// Names the buttons. While the player information bar is up it can only be closed. The next page is
// for the batters and the pitchers of the majors, and an empty list has nothing to sort or open.
void cFEPlayerStats::UpdateNavBar() {
    if (mPlayerInfoBar->GetPlayer2() != 0) {
        mNavBar->Add(3, 14242, COMMAND_SHOW_PLAYER);
        mNavBar->Remove(2);
        mNavBar->Remove(0);
    } else {
        mNavBar->Add(3, 6703, COMMAND_SHOW_PLAYER);
        if (mLeagueList->GetValue() == kTeamLevelMajor && mKind != KIND_BASERUNNING &&
            mKind != KIND_FIELDING)
            mNavBar->Add(2, 8270, COMMAND_NEXT_PAGE);
        else
            mNavBar->Remove(2);
        mNavBar->Add(0, 8218, COMMAND_SORT);
    }
    if (mCell->GetRowCount() == mCell->GetFirstRow()) {
        mNavBar->Remove(3);
        mNavBar->Remove(0);
    }
}

// Has nothing of its own to put away.
void cFEPlayerStats::OnExit() {
    cFEMenuScreen::OnExit();
}

// Gives the teams of the chosen league to the choice of the team; once its playoffs are on, only
// those that reached them. Then lists the players of the team that shows.
void cFEPlayerStats::OnLeagueChanged() {
    int level = mLeagueList->GetValue();
    mTeamLogos->SetLeague(level, false);
    mTeamNames->SetLeague(level, false);
    if (GetPlayoffRound(level) >= PLAYOFF_ROUND_DIVISION) {
        unsigned int teams[MAX_PLAYOFF_TEAMS];
        int count = ListPlayoffTeams(teams, level);
        for (int i = mTeamLogos->GetCount() - 1; i >= 0; i--) {
            if (!IsTeamListed(teams, count, mTeamLogos->GetTeamKeyAt(i))) {
                mTeamLogos->Remove(i);
                mTeamNames->Remove(i);
            }
        }
        mTeamLogos->SetIndex(0);
        mTeamNames->SetIndex(0);
    }
    switch (level) {
    case kTeamLevelAAA:
    case kTeamLevelAA:
    case kTeamLevelA:
        mHasTwoYears = false;
        break;
    case kTeamLevelMajor:
        mHasTwoYears = cFESettings::Get()->IsFranchise();
        break;
    }
    mStatLevel = mIsFranchise ? level : kTeamLevelMajor;
    SkipMissingPages();
    if (mCell->GetRowCount() != mCell->GetFirstRow())
        mCell->SetSelection(mCell->GetFirstRow(), mCell->GetFirstColumn());
    OnTeamChanged();
    UpdateTitle();
}

// Says which statistics of the player are shown and for which time.
void cFEPlayerStats::UpdateTitle() {
    unsigned short text[100];
    FormatTitle(text, mKind, mStatsPage);
    Get("STATSSTATE", true)->AsText()->SetText(text);
}

// Lists the two clubs of every series of the first round.
int cFEPlayerStats::ListPlayoffTeams(unsigned int* teams, int level) {
    int round = GetFirstPlayoffRound(level);
    cPlayoffSeries series[kMaxPlayoffSeries];
    int count = ListPlayoffSeries(round, series, kMaxPlayoffSeries, level);
    for (int i = 0; i < count; i++) {
        teams[i * 2] = series[i].GetHomeTeam();
        teams[i * 2 + 1] = series[i].GetAwayTeam();
    }
    return count * 2;
}

// Whether a team is in a list.
bool cFEPlayerStats::IsTeamListed(const unsigned int* teams, int count, unsigned int team) {
    for (int i = 0; i < count; i++) {
        if (teams[i] == team)
            return true;
    }
    return false;
}

// Lists the players of the chosen team and sorts them as they were sorted before.
void cFEPlayerStats::OnTeamChanged() {
    int column = mCell->GetColumn();
    UpdateList(true);
    if (mCell->GetRowCount() > 1)
        mCell->SetColumn(column);
    mIsUsualOrder ^= 1;
    SortByColumn(Get("CELL", true)->AsGridGroup()->GetColumn());
    UpdateNavBar();
}

// The place of a team in a list, or 0 if it is not there.
int cFEPlayerStats::FindTeam(const unsigned int* teams, int count, unsigned int team) {
    for (int i = 0; i < count; i++) {
        if (teams[i] == team)
            return i;
    }
    return 0;
}

// Runs the command that was picked on the navigation bar.
void cFEPlayerStats::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        GoBack();
        break;
    case COMMAND_SORT:
        SortBySelected();
        break;
    case COMMAND_SHOW_PLAYER:
        TogglePlayerInfo();
        break;
    case COMMAND_NEXT_PAGE:
        ShowNextStats();
        break;
    }
}

// Moves left in the table, unless the player information bar is up.
bool cFEPlayerStats::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the table stops scrolling.
bool cFEPlayerStats::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the table, unless the player information bar is up.
bool cFEPlayerStats::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the table stops scrolling.
bool cFEPlayerStats::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// The list moved while the player information bar is up: the bar goes on to the player who is
// selected now, or closes when the row has none.
void cFEPlayerStats::Unk240() {
    if (mCell->GetRowCount() > 0) {
        unsigned int shown = mPlayerInfoBar->GetPlayer2();
        unsigned int player = mPlayers[mCell->GetRow()];
        if (shown != 0 && shown != player) {
            if (player == 0)
                TogglePlayerInfo();
            else
                mPlayerInfoBar->SetPlayer2(player);
        }
    }
}

// Moves up in the list of players.
bool cFEPlayerStats::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEPlayerStats::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEPlayerStats::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEPlayerStats::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Turns the team back.
bool cFEPlayerStats::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFEPlayerStats::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFEPlayerStats::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFEPlayerStats::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Turns the league back.
bool cFEPlayerStats::OnPrevious2(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEPlayerStats::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEPlayerStats::OnNext2(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEPlayerStats::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}

// The pointer picks a player and opens the player's card. The first row holds the headings.
bool cFEPlayerStats::Unk258(cFEElement* element, int cell, int row, int column) {
    if (element == mCell && row > 0) {
        mCell->SetRow(row);
        OnNavBar(COMMAND_SHOW_PLAYER, GetId());
    }
    return false;
}

// Another team or another league was chosen: lists its players.
void cFEPlayerStats::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        OnTeamChanged();
    } else if (spin == mLeagueSpin) {
        OnLeagueChanged();
    }
}

// Sorts the players by a column, and those that are equal there by the first column. The same
// column again turns the order around.
void cFEPlayerStats::SortByColumn(int column) {
    if (mPlayers[1] == 0)
        return;
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    if (mSortedColumn == column) {
        mIsUsualOrder ^= 1;
    } else {
        mSortedColumn = column;
        mIsUsualOrder = true;
    }
    int index = column - 1;
    bool isDescending;
    if (mKind == KIND_BATTING)
        isDescending = sBattingStatColumns[index].mIsDescending;
    else if (mKind == KIND_PITCHING)
        isDescending = sPitchingStatColumns[index].mIsDescending;
    else if (mKind == KIND_FIELDING)
        isDescending = sFieldingStatColumns[index].mIsDescending;
    else if (mKind == KIND_BASERUNNING)
        isDescending = sBaserunningStatColumns[index].mIsDescending;
    else
        isDescending = true;
    if (!mIsUsualOrder)
        isDescending = !isDescending;
    grid->SortRows(1, !isDescending, mPlayers);
    grid->SortRows(column, isDescending, mPlayers);
    ShowSelectedPlayer();
}

// Shows the selected player's numbers for the page in the panel, or hides it for a row without one.
void cFEPlayerStats::ShowSelectedPlayer() {
    unsigned int player = mPlayers[Get("CELL", true)->AsGridGroup()->GetRow()];
    int split = GetSplit(mStatsPage);
    int isThisYear = IsThisYear(mStatLevel, GetYear(mStatsPage));
    if (player == 0) {
        mBatPitchStats->SetVisible(false);
        return;
    }
    mBatPitchStats->SetVisible(true);
    int set;
    if (isThisYear)
        set = STATS_THIS_YEAR;
    else
        set = STATS_LAST_YEAR;
    if (set == STATS_THIS_YEAR && mIsFranchise)
        set = GetLevelStatSet(mLeagueList->GetValue(), true);
    mBatPitchStats->Show(player, true, set, split, mKind == KIND_BATTING);
}

// The pointer picked a cell of the table: a heading sorts by its column, a number selects its row.
bool cFEPlayerStats::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == Get("CELL", true)->AsGridGroup()) {
        cFEGridGroup* grid = (cFEGridGroup*)element;
        if (row == 0 && column >= grid->GetFirstColumn()) {
            SortByColumn(column);
            grid->SetSelection(grid->GetFirstRow(), column);
        } else if (row >= grid->GetFirstRow() && column < grid->GetFirstColumn()) {
            grid->SetRow(row);
        }
    }
    return false;
}

// Another player was selected: shows the panel.
void cFEPlayerStats::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
}

// Goes on from a page that there is not to the next one that there is.
void cFEPlayerStats::SkipMissingPages() {
    if (mStatsPage >= NUM_PAGES) {
        mStatsPage = 0;
        return;
    }
    if (mStatLevel > kTeamLevelMajor) {
        if (!mHasTwoYears) {
            mStatsPage = 0;
            return;
        }
        if (mStatsPage == 1 || mStatsPage == 2) {
            mStatsPage = PAGES_PER_YEAR;
            return;
        }
        if (mStatsPage > PAGES_PER_YEAR) {
            mStatsPage = 0;
            return;
        }
    }
    if (mKind == KIND_FIELDING || mKind == KIND_BASERUNNING) {
        mStatsPage = 0;
        return;
    }
    if (!mHasTwoYears && mStatsPage >= PAGES_PER_YEAR)
        mStatsPage -= PAGES_PER_YEAR;
}

// Leaves the screen.
void cFEPlayerStats::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Sorts the players by the selected column.
void cFEPlayerStats::SortBySelected() {
    SortByColumn(Get("CELL", true)->AsGridGroup()->GetColumn());
    FrontendAudio::Get()->Play(163);
}

// Opens the player information bar with the selected player, or closes it. The team can not be
// changed while it is up.
void cFEPlayerStats::TogglePlayerInfo() {
    if (mCell->GetRowCount() > 0) {
        unsigned int player = 0;
        int row = mCell->GetRow();
        if (mPlayerInfoBar->GetPlayer2() == 0) {
            player = mPlayers[row];
            mTeamSpin->SetArrowsVisible(false);
            mTeamSpin->SetEnabled(false);
        } else {
            mCell->SetEnabled(true);
            mTeamSpin->SetArrowsVisible(true);
            mTeamSpin->SetEnabled(true);
        }
        FrontendAudio::Get()->Play(163);
        bool isFranchise = cFESettings::Get()->IsFranchise();
        mPlayerInfoBar->ShowPlayers(0, player, false, GetStatSet(mStatLevel, GetYear(mStatsPage)),
                                    0, 0, true, false, isFranchise, !mIsFranchise);
        mPlayerInfoBar->ShowArrows(1, mCell->GetRowCount() > 1);
        UpdateNavBar();
    }
}

// Shows the next set of statistics.
void cFEPlayerStats::ShowNextStats() {
    FrontendAudio::Get()->Play(163);
    mStatsPage++;
    SkipMissingPages();
    UpdateTitle();
    UpdateList(0);
}

// Writes the year of a page into a text.
unsigned short* cFEPlayerStats::FormatYear(unsigned short* text, int year) {
    int id = 8269;
    switch (year) {
    case YEAR_THIS:
        id = 8269;
        break;
    case YEAR_LAST:
        id = 8272;
        break;
    case YEAR_PLAYOFFS:
        id = 8273;
        break;
    case YEAR_REGULAR_SEASON:
        id = 8274;
        break;
    }
    USTR_strcpy(text, gLocale->GetText(id));
    return text;
}

// Writes against whom the numbers are into a text: left-handed or right-handed batters for a
// pitcher, pitchers for the others, or all of them.
unsigned short* cFEPlayerStats::FormatSplit(unsigned short* text, int kind, int split) {
    bool isPitching = kind == KIND_PITCHING;
    int id = 8301;
    switch (split) {
    case SPLIT_LEFT:
        id = isPitching ? 8302 : 8304;
        break;
    case SPLIT_RIGHT:
        id = isPitching ? 8303 : 8305;
        break;
    case ALL_STAT_SPLITS:
        id = 8301;
        break;
    }
    USTR_strcpy(text, gLocale->GetText(id));
    return text;
}

// Writes the year of a page and against whom its numbers are.
unsigned short* cFEPlayerStats::FormatTitle(unsigned short* text, int kind, int page) {
    unsigned short year[100];
    unsigned short split[100];
    FormatYear(year, GetYear(page));
    FormatSplit(split, kind, GetSplit(page));
    USTR_substitute2(text, gLocale->GetText(9012), year, split);
    return text;
}

// The time that a page is for: the first three pages are for this year or the playoffs, the others
// for last year or the regular season.
int cFEPlayerStats::GetYear(int page) {
    bool isPlayoffs = cFESettings::Get()->IsFranchise() &&
                      GetPlayoffRound(cFESettings::Get()->mData.mUnk600) > PLAYOFF_ROUND_NONE;
    bool isFirst = true;
    switch (page) {
    case 0:
    case 1:
    case 2:
        isFirst = true;
        break;
    case 3:
    case 4:
    case 5:
        isFirst = false;
        break;
    }
    if (!isPlayoffs)
        return isFirst ? YEAR_THIS : YEAR_LAST;
    if (isFirst)
        return YEAR_PLAYOFFS;
    return YEAR_REGULAR_SEASON;
}

// Against whom the numbers of a page are. Each year has a page for all, then one for left-handers
// and one for right-handers.
int cFEPlayerStats::GetSplit(int page) {
    switch (page) {
    case 0:
    case 3:
        return ALL_STAT_SPLITS;
    case 1:
    case 4:
        return SPLIT_LEFT;
    case 2:
    case 5:
        return SPLIT_RIGHT;
    }
    return ALL_STAT_SPLITS;
}

// Whether the numbers for a year are in this year's set and not in last year's. The minor leagues
// only have this year's, and the playoffs take the place of this year.
bool cFEPlayerStats::IsThisYear(int level, int year) {
    switch (level) {
    case kTeamLevelMajor:
        switch (year) {
        case YEAR_THIS:
        case YEAR_PLAYOFFS:
            return true;
        case YEAR_LAST:
        case YEAR_REGULAR_SEASON:
            return false;
        }
        break;
    default:
        return true;
    }
    return true;
}

// The set of statistics that holds a level's numbers for a year.
int cFEPlayerStats::GetStatSet(int level, int year) {
    return GetLevelStatSet(level, IsThisYear(level, year));
}
