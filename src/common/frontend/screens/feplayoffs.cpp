#include "common/frontend/screens/feplayoffs.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/playoffs.h"
#include "common/database/standings.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fesettings.h"

// The texts for the three rounds of the playoffs of each league, the last round first.
extern const int lbl_80621970[10];
extern const int lbl_80621998[10][2];
extern const int lbl_806219E8[10];
// The same for the screen CHAMPIONS.
extern const int lbl_80621A10[10];
extern const int lbl_80621A38[10][2];
extern const int lbl_80621A88[10];

// Starts on no club.
cOrganizationWalk::cOrganizationWalk() {
    mLevel = 35; // no level: Start and GetNext set one
    mMajorTeam = 0;
}

// Sets the organization, and the level to start on.
void cOrganizationWalk::Start(int level, unsigned int team) {
    mMajorTeam = team;
    mLevel = level;
}

// The club the walk is on.
unsigned int cOrganizationWalk::GetTeam() {
    return lbl_8061930C->ReadPayloadIntByKey(mLevel, mMajorTeam);
}

// Goes one level down.
unsigned int cOrganizationWalk::GetNext() {
    switch (mLevel) {
    case 0:
        mLevel = 1;
        break;
    case 1:
        mLevel = 2;
        break;
    case 2:
        mLevel = 3;
        break;
    case 3:
        return 0;
    }
    return lbl_8061930C->ReadPayloadIntByKey(mLevel, mMajorTeam);
}

// The text for how a club did in the playoffs.
int GetPlayoffStatusText(int status) {
    switch (status) {
    case RACE_OPEN:
        return 17975;
    case RACE_ELIMINATED:
        return 17973;
    case RACE_CLINCHED:
        return 17974;
    default:
        return 17975;
    }
}

// The text for a round of the playoffs of a league. Round 1 has one for each half of the league.
int GetPlayoffRoundText(int round, int league, int half) {
    if (league > 9)
        league = 0;
    if (round == 0) {
        return lbl_806219E8[league];
    } else if (round == 1) {
        if (half > 1)
            half = 1;
        return lbl_80621998[league][half];
    } else if (round == 2) {
        return lbl_80621970[league];
    }
    return 14262;
}

// The same with the texts that the screen CHAMPIONS shows.
int GetChampionsRoundText(int round, int league, int half) {
    if (league > 9)
        league = 0;
    if (round == 0) {
        return lbl_80621A88[league];
    } else if (round == 1) {
        if (half > 1)
            half = 1;
        return lbl_80621A38[league][half];
    } else if (round == 2) {
        return lbl_80621A10[league];
    }
    return 14262;
}

// The picture of the trophy that the winners of a league or of the finals get, for
// cOnDemandManager::LoadAward.
int GetPlayoffTrophy(int league) {
    int result = 0;

    switch (league) {
    case 0:
    case 1:
        result = 0;
        break;
    case 2:
        result = 12;
        break;
    case 3:
        result = 13;
        break;
    case 4:
        result = 14;
        break;
    case 5:
        result = 15;
        break;
    case 6:
        result = 16;
        break;
    case 7:
        result = 17;
        break;
    case 8:
        result = 18;
        break;
    case 9:
        result = 19;
        break;
    }
    return result;
}

// Finds the playoff series that a game of the season belongs to and gives the settings its round, its
// length and the games that both teams have won. The game's visitors can be the series' home team.
void SetGameSeries(unsigned int game, int level) {
    if (cFESettings::Get()->IsFranchise()) {
        cDatabaseTableManager* database = lbl_8061930C;
        if (database) {
            unsigned int homeTeam = database->GetGameTeam(game, TEAM_HOME, level);
            unsigned int awayTeam = database->GetGameTeam(game, TEAM_AWAY, level);
            cPlayoffSeries playoffSeries;
            int index = -1;
            int round = GetPlayoffRound(level);
            FindPlayoffSeries(&playoffSeries, &index, round, homeTeam);
            unsigned int seriesHomeTeam = playoffSeries.GetHomeTeam();
            int homeWins = 0;
            int awayWins = 0;
            playoffSeries.CountWins(&homeWins, &awayWins);
            cFESeries series;
            series.mRound = round;
            series.mLength = GetPlayoffSeriesLength(round, playoffSeries.GetLeague());
            if (awayTeam == seriesHomeTeam) {
                series.mWins[0] = homeWins;
                series.mWins[1] = awayWins;
            } else {
                series.mWins[0] = awayWins;
                series.mWins[1] = homeWins;
            }
            cFESettings::Get()->SetSeries(series);
        }
    }
}
