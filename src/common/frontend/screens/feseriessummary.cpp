#include "common/frontend/screens/feseriessummary.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/playoffs.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFESeriesSummary::cFESeriesSummary(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mTeamsGrid = 0;
}

// Finds both lists in the layout. The list at the left makes no sound of its own, for it moves with
// the other one.
void cFESeriesSummary::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mTeamsGrid = Get("LHSGRID", true)->AsGridGroup();
    mTeamsGrid->SetSoundEnabled(false);
}

// Shows the series that was chosen in the playoff tree: the two clubs with the games that each has
// won, the score by innings of the games played, and at the left one cell for each game with the
// runs.
void cFESeriesSummary::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    int round = PLAYOFF_ROUND_OVER;
    int league = LEAGUE_AMERICAN;
    int place = 0;
    cFESettings::Get()->mData.GetPlayoffSeries(&round, &place, &league);
    int level = GetLeagueLevel(league);
    cPlayoffSeries series[kMaxPlayoffSeries];
    ListPlayoffSeries(round, series, kMaxPlayoffSeries, level);
    int length = GetPlayoffSeriesLength(round, league);
    if (level != kTeamLevelMajor) {
        int perLeague = round == PLAYOFF_ROUND_LEAGUE ? 2 : 1;
        eLeague first = LEAGUE_AMERICAN;
        eLeague last = LEAGUE_AMERICAN;
        GetLevelLeagues(level, &first, &last);
        place = (league - first) * perLeague + place;
    }
    int game;
    unsigned int games[cPlayoffSeries::kMaxGames];
    int count = 0;
    cDatabaseTableManager* database = gDatabase;
    for (int i = 0; i < length; i++) {
        game = series[place].GetGame(i);
        if (game > -1 && gDatabase->IsGamePlayed(game, level)) {
            if (database->GetGameTeam(game, TEAM_AWAY, level) !=
                database->GetGameTeam(game, TEAM_HOME, level)) {
                count++;
                games[i] = game;
            }
        } else {
            break;
        }
    }
    unsigned int awayTeam = series[place].GetAwayTeam();
    unsigned int homeTeam = series[place].GetHomeTeam();
    cFEGroup* away = Get("AWAY", true)->AsGroup();
    cFEGroup* home = Get("HOME", true)->AsGroup();
    bool isTournament = cFESettings::Get()->IsTournament();
    unsigned int organization = gDatabase->GetLabelRowWord(0);
    unsigned short awayName[20];
    unsigned short homeName[20];
    if (!isTournament) {
        gDatabase->ReadLookupWideTextByKey(TEAMTEXT_NAME, awayTeam, awayName);
        away->Get("NAME", true)->AsText()->SetText(awayName);
        gDatabase->ReadLookupWideTextByKey(TEAMTEXT_NAME, homeTeam, homeName);
        home->Get("NAME", true)->AsText()->SetText(homeName);
        Get("AWAYSTRIPES", true)->AsShapeList()->SelectTeam(awayTeam, false);
        Get("HOMESTRIPES", true)->AsShapeList()->SelectTeam(homeTeam, false);
        away->Get("MEDIUMLOGOS", true)->AsShapeList()->SelectTeam(awayTeam, false);
        home->Get("MEDIUMLOGOS", true)->AsShapeList()->SelectTeam(homeTeam, false);
        away->Get("HUMANCPU", true)->AsShapeList()->SetIndex(IsUserTeam(organization, awayTeam));
        home->Get("HUMANCPU", true)->AsShapeList()->SetIndex(IsUserTeam(organization, homeTeam));
    }
    int awayWins = 0;
    int homeWins = 0;
    series[place].CountWins(&homeWins, &awayWins);
    unsigned short score[8];
    char digits[5];
    sprintf(digits, "%d", awayWins);
    USTR_frombytes(score, (const unsigned char*)digits);
    away->Get("SCORE", true)->AsText()->SetText(score);
    sprintf(digits, "%d", homeWins);
    USTR_frombytes(score, (const unsigned char*)digits);
    home->Get("SCORE", true)->AsText()->SetText(score);
    if (count > 0) {
        if (count > 1)
            mCell->SetVisibleRowCount(2);
        else
            mCell->SetVisibleRowCount(1);
        ShowResults(mCell, games, count, level, 0);
        mCell->SetVisible(true);
        Get("NOGAMES", true)->SetVisible(false);
    } else {
        Get("NOGAMES", true)->SetVisible(true);
        mCell->SetVisible(false);
        mCell->SetEnabled(false);
    }
    if (count <= 2) {
        mCell->Get("VSCROLL", false)->SetVisible(false);
        mTeamsGrid->Get("VSCROLL", false)->SetVisible(false);
    }
    cFEGroup* teams = 0;
    mTeamsGrid->SetRowCount(count, false);
    mTeamsGrid->Init();
    for (int i = 0; i < count; i++) {
        cFEGroup* cell = mTeamsGrid->GetCell(i, 0);
        game = series[place].GetGame(i);
        unsigned int awayKey = database->GetGameTeam(game, TEAM_AWAY, level);
        unsigned int homeKey = database->GetGameTeam(game, TEAM_HOME, level);
        char number[4];
        unsigned short wideNumber[4];
        unsigned short title[12];
        sprintf(number, " %d", i + 1);
        USTR_frombytes(wideNumber, (const unsigned char*)number);
        USTR_substitute2(title, gLocale->GetText(9012), gLocale->GetText(3036),
                         wideNumber);
        cell->Get("GAMENUM", true)->AsText()->SetText(title);
        if (!isTournament) {
            char runs[16];
            teams = cell->Get("FRANCHISE", true)->AsGroup();
            teams->Get("LOGOS1", true)->AsShapeList()->SelectTeam(awayKey, false);
            teams->Get("LOGOS2", true)->AsShapeList()->SelectTeam(homeKey, false);
            sprintf(runs, "%d", database->GetGameRuns(game, TEAM_AWAY, level));
            teams->Get("TEXT1", true)->AsText()->SetText(runs);
            sprintf(runs, "%d", database->GetGameRuns(game, TEAM_HOME, level));
            teams->Get("TEXT2", true)->AsText()->SetText(runs);
        }
        // EA's slip: in a tournament no group was looked up, and this goes through a null pointer.
        teams->SetVisible(true);
    }
}

// Leaves the screen.
bool cFESeriesSummary::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in both lists.
bool cFESeriesSummary::OnUp(int pad) {
    mCell->OnUp();
    mTeamsGrid->OnUp();
    return true;
}

// Up was let go: both lists stop scrolling.
bool cFESeriesSummary::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    mTeamsGrid->OnUpReleased();
    return true;
}

// Moves down in both lists.
bool cFESeriesSummary::OnDown(int pad) {
    mCell->OnDown();
    mTeamsGrid->OnDown();
    return true;
}

// Down was let go: both lists stop scrolling.
bool cFESeriesSummary::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    mTeamsGrid->OnDownReleased();
    return true;
}
