#include "common/frontend/screens/fechampions.h"

#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feplayoffs.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEChampions::cFEChampions(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mSeriesSpin = 0;
    mSeriesList = 0;
    mTeamNames = 0;
    mLogo = 0;
}

// Shows the champions of the level that the calendar was on, with the league of the user's club
// there.
void cFEChampions::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(9);
    mSeriesSpin = Get("SERIESSG", true)->AsSpinGroup();
    mSeriesList = mSeriesSpin->Get("SERIESTL", true)->AsTextList();
    mTeamNames = Get("TEAMNAMES", true)->AsTextList();
    mLogo = Get("LOGO", true)->AsShapeList();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    if (cFESettings::Get()->mStamp != FE_STAMP_AWARDS_OFF_MENU ||
        !cFESettings::Get()->IsTournament())
        navBar->AddAccept();
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU)
        navBar->AddBack();
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    unsigned short text[50];
    USTR_sprintf(text, gLocale->GetText(9915), date.year);
    cFEText* title = Get("TITLE", true)->AsText();
    title->SetText(text);
    PlaceTitle(title, Get("UNDERSCORE", true)->AsShape());
    unsigned int organization = gDatabase->GetLabelRowWord(0);
    int level = cFESettings::Get()->mData.mTeamLevel;
    int team = GetAffiliate(organization, level);
    OnTopBarChange(level, team);
}

// Shows the champions of a level, those of the league of a team first.
void cFEChampions::OnTopBarChange(int level, int team) {
    ShowSeries(level, gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, team));
}

// Lists the winners of the last round of a level: the World Series in the majors, and the series of
// each league below.
void cFEChampions::ShowSeries(int level, int league) {
    cPlayoffSeries series[kMaxPlayoffSeries];
    ListPlayoffSeries(PLAYOFF_ROUND_FINAL, series, kMaxPlayoffSeries, level);
    unsigned int loser = 0;
    unsigned int team;
    mLogo->SetLeague(level, false);
    mSeriesList->Clear();
    switch (level) {
    case kTeamLevelMajor:
        team = series[0].GetWinner(&loser);
        mSeriesList->Add(9925, team);
        mSeriesSpin->SetVisible(false);
        mSeriesSpin->SetEnabled(false);
        mSeriesList->SetIndex(0);
        break;
    case kTeamLevelAAA:
        team = series[0].GetWinner(&loser);
        mSeriesList->Add(9914, team);
        team = series[1].GetWinner(&loser);
        mSeriesList->Add(9913, team);
        mSeriesSpin->SetVisible(true);
        mSeriesSpin->SetEnabled(true);
        mSeriesList->SetIndex(league - LEAGUE_INTERNATIONAL);
        break;
    case kTeamLevelAA:
        team = series[0].GetWinner(&loser);
        mSeriesList->Add(9910, team);
        team = series[1].GetWinner(&loser);
        mSeriesList->Add(9911, team);
        team = series[2].GetWinner(&loser);
        mSeriesList->Add(9912, team);
        mSeriesSpin->SetVisible(true);
        mSeriesSpin->SetEnabled(true);
        mSeriesList->SetIndex(league - LEAGUE_EASTERN);
        break;
    case kTeamLevelA:
        team = series[0].GetWinner(&loser);
        mSeriesList->Add(23153, team);
        team = series[1].GetWinner(&loser);
        mSeriesList->Add(23154, team);
        team = series[2].GetWinner(&loser);
        mSeriesList->Add(23155, team);
        mSeriesSpin->SetVisible(true);
        mSeriesSpin->SetEnabled(true);
        mSeriesList->SetIndex(league - LEAGUE_CALIFORNIA);
        break;
    }
    ShowWinner(league);
}

// Shows the chosen team with its records in the playoffs and the season and the trophy of its
// league. A tournament has none of these but the team.
void cFEChampions::ShowWinner(int league) {
    char text[10];
    unsigned int team = mSeriesList->GetTeamKey();
    int trophy = GetPlayoffTrophy(league);
    sprintf(text, "%d-%d",
            (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1),
            (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, 1));
    if (!cFESettings::Get()->IsTournament()) {
        cFEGroup* group = Get("FRANCHISE", true)->AsGroup();
        cFEGroup* season = group->Get("SEASONRECORD", true)->AsGroup();
        group->GetPath("PLAYOFFRECORD/RECORD")->AsText()->SetText(text);
        sprintf(text, "%d-%d",
                (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 0),
                (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, 0));
        season->Get("RECORD", true)->AsText()->SetText(text);
        Get("TROPHY", true)->SetVisible(false);
        cOnDemandManager::Get()->LoadAward(Get("TROPHY", true)->AsShape(), trophy);
    }
    mLogo->SelectTeam(team, false);
    mTeamNames->SelectTeam(team, false);
}

// The series of another league was chosen: shows its winner.
void cFEChampions::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mSeriesSpin) {
        unsigned int team = mSeriesList->GetTeamKey();
        ShowWinner(gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, team));
    }
}

// Stops loading pictures.
void cFEChampions::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Goes on, except from the champion of a tournament.
bool cFEChampions::OnAccept(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_AWARDS_OFF_MENU ||
        !cFESettings::Get()->IsTournament())
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the screen; that only works when the awards were opened from the menu.
bool cFEChampions::OnBack(int pad) {
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Turns the series back.
bool cFEChampions::OnPrevious(int pad) {
    mSeriesSpin->OnPrevious(true);
    return true;
}

// Stops turning the series back.
bool cFEChampions::OnPreviousReleased(int pad) {
    mSeriesSpin->OnPreviousReleased();
    return true;
}

// Turns the series on.
bool cFEChampions::OnNext(int pad) {
    mSeriesSpin->OnNext(true);
    return true;
}

// Stops turning the series on.
bool cFEChampions::OnNextReleased(int pad) {
    mSeriesSpin->OnNextReleased();
    return true;
}
