#include "common/frontend/screens/feleaders.h"

#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/picklist.h"
#include "common/database/playerlists.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// The headings of the columns, and which of them the minor leagues have too.
namespace {
const int sBattingTitles[NUM_BATTING_LEADERS] = {
    6506, 6507, 6216, 6508, 6550, 6551, 6533, 6534, 6214, 6540, 6535, 6541
};
const int sBattingInMinors[NUM_BATTING_LEADERS] = {
    1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1
};
const int sPitchingTitles[NUM_PITCHING_LEADERS] = {
    6509, 6500, 6519, 6520, 6521, 6522, 6523, 6524, 6525
};
const int sPitchingInMinors[NUM_PITCHING_LEADERS] = {
    1, 1, 1, 0, 1, 1, 0, 0, 1
};
}  // namespace

// Starts with nothing looked up or chosen.
cFELeaders::cFELeaders(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMode = MODE_NONE;
    mStatKind = STATS_BATTING;
    mListedLeague = 0;
    mFirstStatColumn = 0;
    mTeamCount = 0;
    mStat = 0;
    mStatSet = STATS_THIS_YEAR;
    mCategorySpin = 0;
    mLeagueSpin = 0;
    mStatList = 0;
    mLeagueList = 0;
    mGrid = 0;
    mNavBar = 0;
    mPlayerCount = 0;
    mLevel = 0;
    mPreviousLevel = 0;
    mPlayerInfoBar = 0;
    mMajorTeamCount = 0;
}

// Finds the parts of the screen and gets the texts for this year and last year, or for the playoffs
// and the regular season.
void cFELeaders::Init() {
    cFEMenuScreen::Init();
    mCategorySpin = Get("CATEGORY", true)->AsSpinGroup();
    mStatList = mCategorySpin->Get("STATTL", true)->AsTextList();
    mLeagueSpin = Get("LEAGUE", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->Get("LEAGUETL", true)->AsTextList();
    mLeagueList->Clear();
    if (cFESettings::Get()->IsTournament())
        Get("TITLE", true)->AsText()->SetTextId(631);
    DatabaseLocaleResources* locale = gLocale;
    USTR_strcpy(mPlayoffsText, locale->GetText(14946));
    USTR_strcpy(mSeasonText, locale->GetText(8268));
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    USTR_sprintf(mThisYearText, locale->GetText(8300), date.year);
    USTR_sprintf(mLastYearText, locale->GetText(8300), date.year - 1);
    if (GetPlayoffRound(kTeamLevelMajor) >= PLAYOFF_ROUND_DIVISION) {
        mOtherYear[STATS_LAST_YEAR] = mPlayoffsText;
        mOtherYear[STATS_THIS_YEAR] = mSeasonText;
    } else {
        mOtherYear[STATS_LAST_YEAR] = mThisYearText;
        mOtherYear[STATS_THIS_YEAR] = mLastYearText;
    }
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Lists the leagues that the season has now and the leaders of the majors, sorted by the statistic
// of the e-mail that the user comes from.
void cFELeaders::OnEnter() {
    cFEMenuScreen::OnEnter();
    mStatKind = STATS_BATTING;
    ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->HideTeam();
    if (cFESettings::Get()->IsFranchise() == true) {
        mMode = MODE_FRANCHISE;
        mFirstStatColumn = 4;
        mGrid = Get("FRANCHISE", true)->AsGridGroup();
        Get("TOURNAMENT", true)->SetVisible(false);
        if (cSeason::Get()->IsSpringTraining()) {
            mLeagueList->Add(16471, LISTED_SPRING_1);
            mLeagueList->Add(16472, LISTED_SPRING_2);
            mLeagueList->Add(8233, LISTED_MAJORS);
        } else if (cSeason::Get()->IsPlayoffs()) {
            mLeagueList->Add(16461, LEAGUE_AMERICAN);
            mLeagueList->Add(16462, LEAGUE_NATIONAL);
            mLeagueList->Add(8233, LISTED_MAJORS);
        } else {
            mLeagueList->Add(16461, LEAGUE_AMERICAN);
            mLeagueList->Add(16462, LEAGUE_NATIONAL);
            mLeagueList->Add(16463, LEAGUE_INTERNATIONAL);
            mLeagueList->Add(16464, LEAGUE_PACIFIC_COAST);
            mLeagueList->Add(16465, LEAGUE_EASTERN);
            mLeagueList->Add(16466, LEAGUE_SOUTHERN);
            mLeagueList->Add(16467, LEAGUE_TEXAS);
            mLeagueList->Add(22902, LEAGUE_CALIFORNIA);
            mLeagueList->Add(22903, LEAGUE_CAROLINA);
            mLeagueList->Add(22904, LEAGUE_A_3);
            mLeagueList->Add(8233, LISTED_MAJORS);
        }
        mListedLeague = LISTED_MAJORS;
        mLeagueList->SelectValue(LISTED_MAJORS);
        mPreviousLevel = mLevel = GetLevel(mListedLeague);
        if (GetPlayoffRound(mLevel) >= PLAYOFF_ROUND_DIVISION)
            Get("TITLE", true)->AsText()->SetTextId(14430);
    }
    // EA's slip: only a franchise looks the grid up; in any other mode this uses a null pointer.
    mGrid->SetVisible(true);
    mGrid->SetRowCount(MAX_LEADERS + 1, false);
    mGrid->SetSelection(1, mFirstStatColumn);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->Add(0, 8218, COMMAND_LIST);
    if (mMode == MODE_FRANCHISE)
        mNavBar->Add(2, mOtherYear[STATS_THIS_YEAR], COMMAND_YEAR);
    ListTeams();
    bool isFromEmail = cFESettings::Get()->mStamp == FE_STAMP_EMAIL;
    if (isFromEmail == true) {
        int isBatting = 1;
        int stat = 0;
        cFESettings::Get()->mData.GetLeagueLeaders(&isBatting, &stat);
        if (isBatting == 1 && stat < NUM_BATTING_LEADERS) {
            mStatKind = STATS_BATTING;
            mStatList->SetIndex(STATS_BATTING);
            ShowLeaders(stat + mFirstStatColumn, false);
        } else if (isBatting != 1 && stat < NUM_PITCHING_LEADERS) {
            mStatKind = STATS_PITCHING;
            mStatList->SetIndex(STATS_PITCHING);
            ShowLeaders(stat + mFirstStatColumn, false);
        } else {
            ShowLeaders(-1, false);
        }
    } else {
        ShowLeaders(-1, false);
    }
    if (mGrid->GetRowCount() > 0)
        mNavBar->Add(3, mPlayerInfoBar->mVisible ? 14242 : 6703, COMMAND_PLAYER_INFO);
}

// Writes the numbers of the rows and the headings in front of the statistics.
void cFELeaders::ShowHeadings() {
    for (int i = 1; i <= mPlayerCount; i++) {
        char text[8];
        sprintf(text, "%d", i);
        mGrid->SetCellText(i, 0, text, FEELEMENT_TEXT);
    }
    if (mMode == MODE_FRANCHISE) {
        mGrid->SetCellText(0, 1, gLocale->GetText(6262), FEELEMENT_TEXT);
        mGrid->SetCellText(0, 2, gLocale->GetText(3311), FEELEMENT_TEXT);
        mGrid->SetCellText(0, 3, gLocale->GetText(6518), FEELEMENT_TEXT);
    } else {
        mGrid->SetCellText(0, 1, gLocale->GetText(6262), FEELEMENT_TEXT);
        mGrid->SetCellText(0, 2, gLocale->GetText(3320), FEELEMENT_TEXT);
        mGrid->SetCellText(0, 3, gLocale->GetText(3311), FEELEMENT_TEXT);
        mGrid->SetCellText(0, 4, gLocale->GetText(6518), FEELEMENT_TEXT);
    }
}

// Writes the name that the user gave to the organization of a team.
void cFELeaders::GetOrganizationName(unsigned short* text, unsigned int team) {
    cDatabaseTableManager* database = gDatabase;
    for (unsigned int i = 0; i < database->CountLabelRows(); i++) {
        unsigned int organization = database->GetOrganization(team);
        if (database->GetLabelRowWord(i) == organization)
            database->CopyLabelRowText(i, text, 0);
    }
}

// Writes the short name of a team, or "---" for a player without one.
void cFELeaders::GetTeamAbbreviation(char* text, unsigned int team) {
    if (team == 0)
        strcpy(text, "---");
    else
        gDatabase->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, team, text);
}

// Lists the teams whose players are compared: the teams of the chosen league, or once the playoffs
// are on those that reached them.
void cFELeaders::ListTeams() {
    cTeamList<40> teams;
    int round = GetPlayoffRound(mLevel);
    cPlayoffSeries series[kMaxPlayoffSeries];
    int count = 0;
    if (mListedLeague == LISTED_MAJORS) {
        ::ListTeams(&teams, GetLevelTeams(kTeamLevelMajor));
        count = teams.GetCount();
        for (int i = 0; i < count; i++) {
            mMajorTeams[i] = teams.GetPicked();
            teams.Step();
        }
        mMajorTeamCount = count;
        teams.Rewind();
        if (round > PLAYOFF_ROUND_NONE) {
            int seriesCount =
                ListPlayoffSeries(PLAYOFF_ROUND_DIVISION, series, kMaxPlayoffSeries, mLevel);
            count = 0;
            for (int i = 0; i < seriesCount; i++) {
                mTeams[count++] = series[i].GetHomeTeam();
                mTeams[count++] = series[i].GetAwayTeam();
            }
        } else {
            count = -1;
        }
    } else if (round == PLAYOFF_ROUND_NONE) {
        ::ListTeams(&teams, GetTeamSet(mListedLeague));
        teams.Rewind();
        count = teams.GetCount();
        for (int i = 0; i < count; i++) {
            mTeams[i] = teams.GetPicked();
            teams.Step();
        }
    } else {
        int seriesCount;
        if (mLevel == kTeamLevelMajor)
            seriesCount = ListPlayoffSeries(PLAYOFF_ROUND_DIVISION, series, kMaxPlayoffSeries,
                                            kTeamLevelMajor);
        else
            seriesCount =
                ListPlayoffSeries(PLAYOFF_ROUND_LEAGUE, series, kMaxPlayoffSeries, mLevel);
        count = 0;
        for (int i = 0; i < seriesCount; i++) {
            if (IsLeague(series[i].GetLeague(), mListedLeague)) {
                mTeams[count++] = series[i].GetHomeTeam();
                mTeams[count++] = series[i].GetAwayTeam();
            }
        }
    }
    mTeamCount = count;
}

// Whether an entry of the list of leagues stands for a league.
bool cFELeaders::IsLeague(int league, int listed) {
    return GetLeague(listed) == league;
}

// Finds the leaders in a statistic. The columns that the minor leagues do not have do not count.
// Players whose team has not played are left out.
void cFELeaders::FindLeaders(int stat, bool reversed) {
    cPlayerList<3250> players;
    bool isMinors = mLevel != kTeamLevelMajor;
    const int* teams;
    int teamCount;
    if (mListedLeague == LISTED_MAJORS && mMode == MODE_FRANCHISE) {
        teams = mMajorTeams;
        teamCount = mMajorTeamCount;
    } else {
        teamCount = mTeamCount;
        teams = mTeams;
    }
    cDatabaseTableManager* database = gDatabase;
    {
        float values[3250];
        if (mStatKind == STATS_BATTING) {
            for (int i = 0; i < NUM_BATTING_LEADERS; i++) {
                if (stat >= i && isMinors && !sBattingInMinors[i])
                    stat++;
            }
            switch (stat) {
            case LEADERS_AVERAGE:
                SortByBattingAverage(database, players, values, teams, teamCount, BATTING_AVERAGE,
                                     mStatSet, IsRegularHitter, !reversed, MAX_LEADERS);
                break;
            case LEADERS_HOME_RUNS:
                SortByBattingSplit(database, players, values, teams, teamCount, BATTING_HOME_RUNS,
                                   mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_RUNS_BATTED_IN:
                SortByBattingSplit(database, players, values, teams, teamCount,
                                   BATTING_RUNS_BATTED_IN, mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_STEALS:
                SortByBattingTotal(database, players, values, teams, teamCount, BATTING_STEALS,
                                   mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_RUNS:
                SortByBattingTotal(database, players, values, teams, teamCount, BATTING_RUNS,
                                   mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_HITS:
                SortByBattingAverage(database, players, values, teams, teamCount, BATTING_HITS,
                                     mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_DOUBLES:
                SortByBattingSplit(database, players, values, teams, teamCount, BATTING_DOUBLES,
                                   mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_TRIPLES:
                SortByBattingSplit(database, players, values, teams, teamCount, BATTING_TRIPLES,
                                   mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_WALKS:
                SortByBattingSplit(database, players, values, teams, teamCount, BATTING_WALKS,
                                   mStatSet, 0, !reversed, MAX_LEADERS);
                break;
            case LEADERS_ON_BASE:
                SortByBattingAverage(database, players, values, teams, teamCount, BATTING_ON_BASE,
                                     mStatSet, IsRegularHitter, !reversed, MAX_LEADERS);
                break;
            case LEADERS_TOTAL_BASES:
                SortByBattingAverage(database, players, values, teams, teamCount,
                                     BATTING_TOTAL_BASES, mStatSet, IsRegularHitter, !reversed,
                                     MAX_LEADERS);
                break;
            case LEADERS_SLUGGING:
                SortByBattingAverage(database, players, values, teams, teamCount, BATTING_SLUGGING,
                                     mStatSet, IsRegularHitter, !reversed, MAX_LEADERS);
                break;
            }
        } else {
            for (int i = 0; i < NUM_PITCHING_LEADERS; i++) {
                if (stat >= i && isMinors && !sPitchingInMinors[i])
                    stat++;
            }
            switch (stat) {
            case LEADERS_EARNED_RUN_AVERAGE:
                SortByPitchingAverage(database, players, values, teams, teamCount,
                                      PITCHING_EARNED_RUN_AVERAGE, mStatSet, IsRegularPitcher,
                                      reversed, MAX_LEADERS);
                break;
            case LEADERS_WINS:
                SortByPitchingTotal(database, players, values, teams, teamCount, PITCHING_WINS,
                                    mStatSet, (PlayerFilter)(PlayerTest)IsPitcher, !reversed,
                                    MAX_LEADERS);
                break;
            case LEADERS_SAVES:
                SortByPitchingTotal(database, players, values, teams, teamCount, PITCHING_SAVES,
                                    mStatSet, (PlayerFilter)(PlayerTest)IsPitcher, !reversed,
                                    MAX_LEADERS);
                break;
            case LEADERS_OPPONENT_AVERAGE:
                SortByPitchingSplitAverage(database, players, values, teams, teamCount,
                                           PITCHING_OPPONENT_AVERAGE, mStatSet, IsRegularPitcher,
                                           reversed, MAX_LEADERS);
                break;
            case LEADERS_STRIKEOUTS:
                SortByPitchingSplit(database, players, values, teams, teamCount,
                                    PITCHING_STRIKEOUTS, mStatSet,
                                    (PlayerFilter)(PlayerTest)IsPitcher,
                                    !reversed, MAX_LEADERS);
                break;
            case LEADERS_WALKS_ALLOWED:
                SortByPitchingSplit(database, players, values, teams, teamCount, PITCHING_WALKS,
                                    mStatSet, (PlayerFilter)(PlayerTest)IsPitcher, reversed,
                                    MAX_LEADERS);
                break;
            case LEADERS_COMPLETE_GAMES:
                SortByPitchingTotal(database, players, values, teams, teamCount,
                                    PITCHING_COMPLETE_GAMES, mStatSet,
                                    (PlayerFilter)(PlayerTest)IsPitcher,
                                    !reversed, MAX_LEADERS);
                break;
            case LEADERS_SHUTOUTS:
                SortByPitchingTotal(database, players, values, teams, teamCount, PITCHING_SHUTOUTS,
                                    mStatSet, (PlayerFilter)(PlayerTest)IsPitcher, !reversed,
                                    MAX_LEADERS);
                break;
            case LEADERS_INNINGS:
                SortByPitchingTotal(database, players, values, teams, teamCount, PITCHING_INNINGS,
                                    mStatSet, (PlayerFilter)(PlayerTest)IsPitcher, !reversed,
                                    MAX_LEADERS);
                break;
            }
        }
    }
    mStat = stat;
    mPlayerCount = players.GetCount();
    cPlayerList<3250> kept;
    kept.AppendList(cPlayerList<40>());
    players.Rewind();
    int row;
    for (row = 0; row < mPlayerCount; row++) {
        unsigned int player = players.GetPicked();
        int games = (int)database->ReadLookupPairFloatByKey(
            TEAM_RECORD_GAMES, database->GetPlayerTeam(player), mStatSet == STATS_THIS_YEAR);
        if (games > 0)
            kept.Append(player);
        players.Step();
    }
    mPlayerCount = kept.GetCount();
    kept.Rewind();
    for (row = 0; row < mPlayerCount; row++) {
        mPlayers[row] = kept.GetPicked();
        kept.Step();
    }
    for (row = mPlayerCount; row < MAX_LEADERS; row++)
        mPlayers[row] = 0;
}

// Another league or the other kind of statistic was chosen: lists its leaders. The player
// information bar changes to the player who is selected now.
void cFELeaders::OnEndFrame() {
    if (mStatKind != mStatList->GetIndex()) {
        if (mListedLeague != mLeagueList->GetValue()) {
            mListedLeague = mLeagueList->GetValue();
            ListTeams();
        }
        mStatKind = mStatList->GetIndex();
        ShowLeaders(-1, false);
    } else if (mLeagueList->GetCount() != 0 && mListedLeague != mLeagueList->GetValue()) {
        mListedLeague = mLeagueList->GetValue();
        mPreviousLevel = mLevel;
        mLevel = GetLevel(mListedLeague);
        if (mLevel == kTeamLevelMajor) {
            if (mStatSet != STATS_LAST_YEAR && mStatSet != STATS_THIS_YEAR)
                mStatSet = STATS_THIS_YEAR;
            mNavBar->Add(2, mOtherYear[mStatSet], COMMAND_YEAR);
        } else {
            mStatSet = GetLevelStatSet(mLevel, 1);
            mNavBar->Remove(2);
        }
        ListTeams();
        ShowSelected(false);
        mPreviousLevel = mLevel;
    }
    if (mGrid->GetRowCount() > 0) {
        int row = mGrid->GetRow();
        unsigned int shown = mPlayerInfoBar->GetPlayer2();
        unsigned int player = mPlayers[row - 1];
        if (shown && shown != player)
            mPlayerInfoBar->SetPlayer2(player);
        mNavBar->Add(3, mPlayerInfoBar->mVisible ? 14242 : 6703, COMMAND_PLAYER_INFO);
    } else {
        mNavBar->Remove(3);
    }
}

// Lists the leaders in the statistic of the selected column.
void cFELeaders::ShowSelected(bool reversed) {
    ShowLeaders(mGrid->GetColumn(), reversed);
}

// Lists the leaders in the statistic of a column; -1 is the first one. Between the majors and the
// minors the same statistic can be in another column.
void cFELeaders::ShowLeaders(int column, bool reversed) {
    SetHighlighted(false);
    int stat = column - mFirstStatColumn;
    if (stat < 0)
        stat = 0;
    if (mLevel != kTeamLevelMajor && mPreviousLevel == kTeamLevelMajor) {
        const int* inMinors = mStatKind == STATS_BATTING ? sBattingInMinors : sPitchingInMinors;
        int count = mStatKind == STATS_BATTING ? NUM_BATTING_LEADERS : NUM_PITCHING_LEADERS;
        int hidden = 0;
        for (int i = 0; i < count; i++) {
            if (stat >= i && !inMinors[i])
                hidden++;
        }
        stat -= hidden;
    }
    if (mLevel == kTeamLevelMajor && mPreviousLevel != kTeamLevelMajor) {
        const int* inMinors = mStatKind == STATS_BATTING ? sBattingInMinors : sPitchingInMinors;
        int count = mStatKind == STATS_BATTING ? NUM_BATTING_LEADERS : NUM_PITCHING_LEADERS;
        for (int i = 0; i < count; i++) {
            if (stat >= i && !inMinors[i])
                stat++;
        }
    }
    FindLeaders(stat, reversed);
    int row = mGrid->GetRow();
    if (row > mPlayerCount)
        row = mPlayerCount;
    int firstColumn = mGrid->GetFirstVisibleColumn();
    int firstRow = mGrid->GetFirstVisibleRow();
    if (mPlayerCount > 0 && (mStatSet == STATS_LAST_YEAR || HasGames(mListedLeague) == true)) {
        mGrid->SetRowCount(mPlayerCount + 1, false);
        switch (mStatKind) {
        case STATS_BATTING:
            ShowBatting();
            break;
        case STATS_PITCHING:
            ShowPitching();
            break;
        }
        mGrid->SetEnabled(true);
        Get("NOLEADERS", true)->SetVisible(false);
        mNavBar->Add(0, 8218, COMMAND_LIST);
    } else {
        row = 0;
        mGrid->SetRowCount(0, false);
        mGrid->Init();
        mGrid->SetEnabled(false);
        mGrid->SetHighlighted(false);
        Get("NOLEADERS", true)->SetVisible(true);
        mNavBar->Remove(0);
    }
    if (row != 0) {
        mGrid->SetHighlighted(false);
        mGrid->SetFirstVisibleColumn(
            MAX(mGrid->GetColumnCount() - mGrid->GetVisibleColumnCount() < firstColumn
                    ? mGrid->GetColumnCount() - mGrid->GetVisibleColumnCount()
                    : firstColumn,
                0));
        mGrid->SetFirstVisibleRow(
            MAX(mGrid->GetRowCount() - mGrid->GetVisibleRowCount() < firstRow
                    ? mGrid->GetRowCount() - mGrid->GetVisibleRowCount()
                    : firstRow,
                0));
        mGrid->SetSelection(row, Max(mFirstStatColumn, stat + mFirstStatColumn));
    }
}

// Writes the leaders with all their batting statistics.
void cFELeaders::ShowBatting() {
    cDatabaseTableManager* database = gDatabase;
    int stat;
    bool isMinors = mLevel != kTeamLevelMajor;
    int columns = mFirstStatColumn;
    for (stat = 0; stat < NUM_BATTING_LEADERS; stat++) {
        if (!isMinors || sBattingInMinors[stat])
            columns++;
    }
    mGrid->SetColumnCount(columns, false);
    mGrid->Init();
    ShowHeadings();
    int column = 0;
    for (stat = 0; stat < NUM_BATTING_LEADERS; stat++) {
        if (!isMinors || sBattingInMinors[stat])
            mGrid->SetCellText(0, column++ + mFirstStatColumn,
                               gLocale->GetText(sBattingTitles[stat]), FEELEMENT_TEXT);
    }
    for (int i = 0; i < mPlayerCount; i++) {
        char text[500];
        unsigned short name[30];
        float average;
        unsigned int player = mPlayers[i];
        int row = i + 1;
        column = 1;
        FormatPlayerName(name, player, FENAME_INITIAL);
        mGrid->SetCellText(row, column++, name, FEELEMENT_TEXT);
        unsigned int team = database->GetPlayerTeam(player);
        if (mMode != MODE_FRANCHISE) {
            GetOrganizationName(name, team);
            mGrid->SetCellText(row, column++, name, FEELEMENT_TEXT);
        }
        GetTeamAbbreviation(text, team);
        mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        int position = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mGrid->SetCellText(row, column++, GetPositionName(position), FEELEMENT_TEXT);
        if (!isMinors || sBattingInMinors[LEADERS_AVERAGE]) {
            average = database->GetBattingAverage(BATTING_AVERAGE, player, mStatSet,
                                                  ALL_STAT_SPLITS);
            FormatAverage(text, average);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_HOME_RUNS]) {
            stat =
                database->GetBattingSplitStat(BATTING_HOME_RUNS, player, mStatSet, ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_RUNS_BATTED_IN]) {
            stat = database->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, mStatSet,
                                                 ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_STEALS]) {
            stat = database->GetBattingStat(BATTING_STEALS, player, mStatSet);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_RUNS]) {
            stat = database->GetBattingStat(BATTING_RUNS, player, mStatSet);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_HITS]) {
            average = database->GetBattingAverage(BATTING_HITS, player, mStatSet, ALL_STAT_SPLITS);
            sprintf(text, "%.0f", average);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_DOUBLES]) {
            stat =
                database->GetBattingSplitStat(BATTING_DOUBLES, player, mStatSet, ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_TRIPLES]) {
            stat =
                database->GetBattingSplitStat(BATTING_TRIPLES, player, mStatSet, ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_WALKS]) {
            stat = database->GetBattingSplitStat(BATTING_WALKS, player, mStatSet, ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_ON_BASE]) {
            average = database->GetBattingAverage(BATTING_ON_BASE, player, mStatSet,
                                                  ALL_STAT_SPLITS);
            FormatAverage(text, average);
            mGrid->SetCellText(row, column++, DropLeadingZero(text), FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_TOTAL_BASES]) {
            average = database->GetBattingAverage(BATTING_TOTAL_BASES, player, mStatSet,
                                                  ALL_STAT_SPLITS);
            sprintf(text, "%.0f", average);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sBattingInMinors[LEADERS_SLUGGING]) {
            average = database->GetBattingAverage(BATTING_SLUGGING, player, mStatSet,
                                                  ALL_STAT_SPLITS);
            FormatAverage(text, average);
            mGrid->SetCellText(row, column++, DropLeadingZero(text), FEELEMENT_TEXT);
        }
    }
    mGrid->SetHighlighted(true);
}

// Writes the leaders with all their pitching statistics.
void cFELeaders::ShowPitching() {
    cDatabaseTableManager* database = gDatabase;
    int stat;
    bool isMinors = mLevel != kTeamLevelMajor;
    int columns = mFirstStatColumn;
    for (stat = 0; stat < NUM_PITCHING_LEADERS; stat++) {
        if (!isMinors || sPitchingInMinors[stat])
            columns++;
    }
    mGrid->SetColumnCount(columns, false);
    mGrid->Init();
    ShowHeadings();
    int column = 0;
    for (stat = 0; stat < NUM_PITCHING_LEADERS; stat++) {
        if (!isMinors || sPitchingInMinors[stat])
            mGrid->SetCellText(0, column++ + mFirstStatColumn,
                               gLocale->GetText(sPitchingTitles[stat]), FEELEMENT_TEXT);
    }
    for (int i = 0; i < mPlayerCount; i++) {
        char text[500];
        unsigned short name[30];
        float average;
        unsigned int player = mPlayers[i];
        int row = i + 1;
        column = 1;
        FormatPlayerName(name, player, FENAME_INITIAL);
        mGrid->SetCellText(row, column++, name, FEELEMENT_TEXT);
        unsigned int team = database->GetPlayerTeam(player);
        if (mMode != MODE_FRANCHISE) {
            GetOrganizationName(name, team);
            mGrid->SetCellText(row, column++, name, FEELEMENT_TEXT);
        }
        GetTeamAbbreviation(text, team);
        mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        int position = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mGrid->SetCellText(row, column++, GetPositionName(position), FEELEMENT_TEXT);
        if (!isMinors || sPitchingInMinors[LEADERS_EARNED_RUN_AVERAGE]) {
            average = database->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, mStatSet);
            FormatEarnedRunAverage(text, average);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_WINS]) {
            stat = database->GetPitchingStat(PITCHING_WINS, player, mStatSet);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_SAVES]) {
            stat = database->GetPitchingStat(PITCHING_SAVES, player, mStatSet);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_OPPONENT_AVERAGE]) {
            average = database->GetPitchingSplitAverage(PITCHING_OPPONENT_AVERAGE, player, mStatSet,
                                                        ALL_STAT_SPLITS);
            FormatAverage(text, average);
            mGrid->SetCellText(row, column++, DropLeadingZero(text), FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_STRIKEOUTS]) {
            stat = database->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, mStatSet,
                                                  ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_WALKS_ALLOWED]) {
            stat =
                database->GetPitchingSplitStat(PITCHING_WALKS, player, mStatSet, ALL_STAT_SPLITS);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_COMPLETE_GAMES]) {
            stat = database->GetPitchingStat(PITCHING_COMPLETE_GAMES, player, mStatSet);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_SHUTOUTS]) {
            stat = database->GetPitchingStat(PITCHING_SHUTOUTS, player, mStatSet);
            sprintf(text, "%d", stat);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
        if (!isMinors || sPitchingInMinors[LEADERS_INNINGS]) {
            average = database->GetPitchingStat(PITCHING_INNINGS, player, mStatSet) +
                      database->GetPitchingStat(PITCHING_OUTS, player, mStatSet) * 0.1f;
            sprintf(text, "%.1f", average);
            mGrid->SetCellText(row, column++, text, FEELEMENT_TEXT);
        }
    }
    mGrid->SetHighlighted(true);
}

// Moves left in the list of players, unless the player information bar is up.
bool cFELeaders::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mGrid->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFELeaders::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mGrid->OnLeftReleased();
    return true;
}

// Moves right in the list of players, unless the player information bar is up.
bool cFELeaders::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mGrid->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFELeaders::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mGrid->OnRightReleased();
    return true;
}

// Moves up in the list of players.
bool cFELeaders::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFELeaders::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFELeaders::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFELeaders::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Turns back the league, unless the player information bar is up.
bool cFELeaders::OnPrevious(int pad) {
    if (!mPlayerInfoBar->mVisible && mMode != MODE_TOURNAMENT)
        mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning back the league.
bool cFELeaders::OnPreviousReleased(int pad) {
    if (!mPlayerInfoBar->mVisible && mMode != MODE_TOURNAMENT)
        mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns on the league, unless the player information bar is up.
bool cFELeaders::OnNext(int pad) {
    if (!mPlayerInfoBar->mVisible && mMode != MODE_TOURNAMENT)
        mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning on the league.
bool cFELeaders::OnNextReleased(int pad) {
    if (!mPlayerInfoBar->mVisible && mMode != MODE_TOURNAMENT)
        mLeagueSpin->OnNextReleased();
    return true;
}

// Turns back the kind of statistic, unless the player information bar is up.
bool cFELeaders::OnPrevious2(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning back the kind of statistic.
bool cFELeaders::OnPrevious2Released(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnPreviousReleased();
    return true;
}

// Turns on the kind of statistic, unless the player information bar is up.
bool cFELeaders::OnNext2(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnNext(true);
    return true;
}

// Stops turning on the kind of statistic.
bool cFELeaders::OnNext2Released(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnNextReleased();
    return true;
}

// The pointer picks a heading, and the list is sorted by it, or a row.
bool cFELeaders::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element != mGrid)
        return false;
    cFEGridGroup* grid = (cFEGridGroup*)element;
    if (row == 0 && column >= grid->GetFirstColumn()) {
        FrontendAudio::Get()->Play(163);
        grid->SetSelection(grid->GetFirstRow(), column);
        ShowSelected(false);
    } else if (row >= grid->GetFirstRow() && column < grid->GetFirstColumn()) {
        grid->SetRow(row);
    }
    return true;
}

// The pointer picks a player and opens the player's card.
bool cFELeaders::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mGrid) {
        mGrid->SetRow(row);
        OnNavBar(COMMAND_PLAYER_INFO, GetId());
    }
    return false;
}

// Whether a game has been played that the statistics of an entry of the list can come from. For the
// International League any game of the level counts, one of the Pacific Coast League too; every
// other league needs a game of one of its own teams.
bool cFELeaders::HasGames(int listed) {
    cDatabaseTableManager* database = gDatabase;
    if (mMode == MODE_FRANCHISE) {
        if (listed == LISTED_SPRING_1 || listed == LISTED_SPRING_2)
            return true;
        for (unsigned int i = 0; i < database->CountGames(mLevel); i++) {
            if (database->IsGamePlayed(i, mLevel)) {
                if (listed == LISTED_MAJORS || listed == LEAGUE_INTERNATIONAL)
                    return true;
                int league = GetLeague(listed);
                for (int side = 0; side < NUM_TEAM_SIDES; side++) {
                    if (database->ReadLookupIntByKey(
                            TEAM_LEAGUE, database->GetGameTeam(i, side == 0, mLevel)) == league)
                        return true;
                }
            }
        }
        return false;
    }
    int count = database->CountGames(mLevel);
    for (int i = 0; i < count; i++) {
        if (database->IsGamePlayed(i, mLevel))
            return true;
    }
    return false;
}

// The league that an entry of the list stands for; the first one for the entries that are not one
// league.
int cFELeaders::GetLeague(int listed) {
    switch (listed) {
    case LEAGUE_AMERICAN:
        return LEAGUE_AMERICAN;
    case LEAGUE_NATIONAL:
        return LEAGUE_NATIONAL;
    case LEAGUE_INTERNATIONAL:
        return LEAGUE_INTERNATIONAL;
    case LEAGUE_PACIFIC_COAST:
        return LEAGUE_PACIFIC_COAST;
    case LEAGUE_EASTERN:
        return LEAGUE_EASTERN;
    case LEAGUE_SOUTHERN:
        return LEAGUE_SOUTHERN;
    case LEAGUE_TEXAS:
        return LEAGUE_TEXAS;
    case LEAGUE_CALIFORNIA:
        return LEAGUE_CALIFORNIA;
    case LEAGUE_CAROLINA:
        return LEAGUE_CAROLINA;
    case LEAGUE_A_3:
        return LEAGUE_A_3;
    default:
        return LEAGUE_AMERICAN;
    }
}

// The level of an entry of the list.
int cFELeaders::GetLevel(int listed) {
    switch (listed) {
    case LISTED_MAJORS:
    case LISTED_SPRING_1:
    case LISTED_SPRING_2:
        return kTeamLevelMajor;
    default:
        return GetLeagueLevel(GetLeague(listed));
    }
}

// The teams of an entry of the list, as ListTeams takes them.
unsigned int cFELeaders::GetTeamSet(int listed) {
    switch (listed) {
    case LISTED_MAJORS:
        return TEAMS_MAJORS | TEAMS_WITHOUT_ALL_STARS;
    case LISTED_SPRING_1:
        return TEAMS_UNK4000000 | TEAMS_WITHOUT_ALL_STARS;
    case LISTED_SPRING_2:
        return TEAMS_UNK8000000 | TEAMS_WITHOUT_ALL_STARS;
    case NUM_LISTED:
    default:
        return GetLeagueTeams(GetLeague(listed)) | TEAMS_WITHOUT_ALL_STARS;
    }
}

// The buttons: leave, sort by the selected column, open the player information bar, change the
// year.
void cFELeaders::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        cFEManager::Get()->GoToNextScreen(this);
        break;
    case COMMAND_LIST:
        if (mPlayerCount > 0)
            FrontendAudio::Get()->Play(163);
        ShowSelected(false);
        break;
    case COMMAND_YEAR:
        if (mMode == MODE_FRANCHISE) {
            FrontendAudio::Get()->Play(163);
            if (mStatSet == STATS_LAST_YEAR)
                mStatSet = STATS_THIS_YEAR;
            else
                mStatSet = STATS_LAST_YEAR;
            if (mLevel == kTeamLevelMajor)
                mNavBar->Add(2, mOtherYear[mStatSet], COMMAND_YEAR);
            ShowSelected(false);
        }
        break;
    case COMMAND_PLAYER_INFO:
        TogglePlayerInfo();
        break;
    }
}

// Opens the player information bar with the selected player and turns the choices of the screen
// off, or closes it and turns them on again.
void cFELeaders::TogglePlayerInfo() {
    if (mGrid->GetRowCount() > 0) {
        int row = mGrid->GetRow();
        unsigned int player;
        if (mPlayerInfoBar->GetPlayer2() == 0) {
            player = mPlayers[row - 1];
            mNavBar->Add(3, 14242, COMMAND_PLAYER_INFO);
            mNavBar->Remove(2);
            mNavBar->Remove(0);
            mCategorySpin->SetArrowsVisible(false);
            mCategorySpin->SetEnabled(false);
            mLeagueSpin->SetArrowsVisible(false);
            mLeagueSpin->SetEnabled(false);
        } else {
            player = 0;
            mNavBar->Add(3, mPlayerInfoBar->mVisible ? 14242 : 6703, COMMAND_PLAYER_INFO);
            if (mLevel == kTeamLevelMajor)
                mNavBar->Add(2, mOtherYear[mStatSet], COMMAND_YEAR);
            mNavBar->Add(0, 8218, COMMAND_LIST);
            mGrid->SetEnabled(true);
            mCategorySpin->SetArrowsVisible(true);
            mCategorySpin->SetEnabled(true);
            mLeagueSpin->SetArrowsVisible(true);
            mLeagueSpin->SetEnabled(true);
        }
        FrontendAudio::Get()->Play(163);
        mPlayerInfoBar->ShowPlayers(0, player, false, mStatSet, 0, 0, true, false,
                                    cFESettings::Get()->IsFranchise(), false);
        mPlayerInfoBar->ShowArrows(cFEPlayerInfoBar::SIDE_RIGHT, mGrid->GetRowCount() > 1);
    }
}
