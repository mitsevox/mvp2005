// leagues.cpp: the levels of play, their leagues and the divisions of those. The path and the names
// are ours (evidence.tsv).
#include "common/database/leagues.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "gamelib/corelib/hashtable.h"
#include "common/database/seasoncalendar.h"

// The levels of the leagues.
const char* gLevelNames[5] = {
    "MLB", "AAA", "AA", "A", "Unknown",
};

// The first and the last league of a level.
void GetLevelLeagues(int level, eLeague* first, eLeague* last)
{
    switch (level) {
    case kTeamLevelMajor:
        *first = LEAGUE_AMERICAN;
        *last = LEAGUE_NATIONAL;
        break;
    case kTeamLevelAAA:
        *first = LEAGUE_INTERNATIONAL;
        *last = LEAGUE_PACIFIC_COAST;
        break;
    case kTeamLevelAA:
        *first = LEAGUE_EASTERN;
        *last = LEAGUE_TEXAS;
        break;
    case kTeamLevelA:
        *first = LEAGUE_CALIFORNIA;
        *last = LEAGUE_A_3;
        break;
    default:
        *first = LEAGUE_AMERICAN;
        *last = LEAGUE_NATIONAL;
        break;
    }
}

// The first and the last division of a level.
void GetLevelDivisions(int level, int* first, int* last)
{
    switch (level) {
    case kTeamLevelMajor:
        *first = DIVISION_AMERICAN_FIRST;
        *last = DIVISION_NATIONAL_LAST;
        break;
    case kTeamLevelAAA:
        *first = DIVISION_INTERNATIONAL_FIRST;
        *last = DIVISION_PACIFIC_COAST_LAST;
        break;
    case kTeamLevelAA:
        *first = DIVISION_EASTERN_FIRST;
        *last = DIVISION_TEXAS_LAST;
        break;
    case kTeamLevelA:
        *first = DIVISION_CALIFORNIA_FIRST;
        *last = DIVISION_A_3_LAST;
        break;
    default:
        *first = DIVISION_AMERICAN_FIRST;
        *last = DIVISION_NATIONAL_LAST;
        break;
    }
}

// The text ID of the name of a level.
int GetLevelText(int level)
{
    switch (level) {
    case kTeamLevelMajor:
        return 0x3FB7;
    case kTeamLevelAAA:
        return 0x3FB8;
    case kTeamLevelAA:
        return 0x3FB9;
    case kTeamLevelA:
        return 0x5975;
    }
    return 0;
}

// The organization's column that holds its team at a level.
int GetLevelTeamField(int level)
{
    switch (level) {
    case kTeamLevelMajor:
        return ORG_TEAM_MLB;
    case kTeamLevelAAA:
        return ORG_TEAM_AAA;
    case kTeamLevelAA:
        return ORG_TEAM_AA;
    case kTeamLevelA:
        return ORG_TEAM_A;
    }
    return ORG_TEAM_MLB;
}

// The set of statistics for a level. The database keeps last year only for the majors.
int GetLevelStatSet(int level, int isThisYear)
{
    switch (level) {
    case kTeamLevelMajor:
        return isThisYear == 1 ? STATS_THIS_YEAR : STATS_LAST_YEAR;
    case kTeamLevelAAA:
        return STATS_AAA;
    case kTeamLevelAA:
        return STATS_AA;
    case kTeamLevelA:
        return STATS_A;
    }
    return STATS_THIS_YEAR;
}

// Whether one of the leagues of a level has wild cards in its divisions. The last league is left
// out.
int HasLevelDivisionWildCards(int level)
{
    eLeague first = NUM_LEAGUES;
    eLeague last = NUM_LEAGUES;
    GetLevelLeagues(level, &first, &last);
    int hasWildCards = 0;
    for (eLeague league = first; league < last; ++league)
        hasWildCards = hasWildCards || HasDivisionWildCards(league);
    return hasWildCards;
}

// The level that a league plays at.
int GetLeagueLevel(int league)
{
    switch (league) {
    case LEAGUE_AMERICAN:
    case LEAGUE_NATIONAL:
    case LEAGUE_SPECIAL:
        return kTeamLevelMajor;
    case LEAGUE_INTERNATIONAL:
    case LEAGUE_PACIFIC_COAST:
        return kTeamLevelAAA;
    case LEAGUE_EASTERN:
    case LEAGUE_SOUTHERN:
    case LEAGUE_TEXAS:
        return kTeamLevelAA;
    case LEAGUE_CALIFORNIA:
    case LEAGUE_CAROLINA:
    case LEAGUE_A_3:
        return kTeamLevelA;
    }
    return kTeamLevelCount;
}

// The first and the last division of a league.
void GetLeagueDivisions(int league, eDivision* first, eDivision* last)
{
    switch (league) {
    case LEAGUE_AMERICAN:
        *first = DIVISION_AMERICAN_FIRST;
        *last = DIVISION_AMERICAN_LAST;
        break;
    case LEAGUE_NATIONAL:
        *first = DIVISION_NATIONAL_FIRST;
        *last = DIVISION_NATIONAL_LAST;
        break;
    case LEAGUE_INTERNATIONAL:
        *first = DIVISION_INTERNATIONAL_FIRST;
        *last = DIVISION_INTERNATIONAL_LAST;
        break;
    case LEAGUE_PACIFIC_COAST:
        *first = DIVISION_PACIFIC_COAST_FIRST;
        *last = DIVISION_PACIFIC_COAST_LAST;
        break;
    case LEAGUE_EASTERN:
        *first = DIVISION_EASTERN_FIRST;
        *last = DIVISION_EASTERN_LAST;
        break;
    case LEAGUE_SOUTHERN:
        *first = DIVISION_SOUTHERN_FIRST;
        *last = DIVISION_SOUTHERN_LAST;
        break;
    case LEAGUE_TEXAS:
        *first = DIVISION_TEXAS_FIRST;
        *last = DIVISION_TEXAS_LAST;
        break;
    case LEAGUE_CALIFORNIA:
        *first = DIVISION_CALIFORNIA_FIRST;
        *last = DIVISION_CALIFORNIA_LAST;
        break;
    case LEAGUE_CAROLINA:
        *first = DIVISION_CAROLINA_FIRST;
        *last = DIVISION_CAROLINA_LAST;
        break;
    case LEAGUE_A_3:
        *first = DIVISION_A_3_FIRST;
        *last = DIVISION_A_3_LAST;
        break;
    default:
        *first = DIVISION_AMERICAN_FIRST;
        *last = DIVISION_NATIONAL_LAST;
        break;
    }
}

// The text ID of the name of a league.
int GetLeagueText(int league)
{
    switch (league) {
    case LEAGUE_SPECIAL:
        return 0x4065;
    case LEAGUE_AMERICAN:
        return 0x1C3E;
    case LEAGUE_NATIONAL:
        return 0x1C3F;
    case LEAGUE_INTERNATIONAL:
        return 0x2080;
    case LEAGUE_PACIFIC_COAST:
        return 0x2081;
    case LEAGUE_EASTERN:
        return 0x2082;
    case LEAGUE_SOUTHERN:
        return 0x2083;
    case LEAGUE_TEXAS:
        return 0x2084;
    case LEAGUE_CALIFORNIA:
        return 0x5979;
    case LEAGUE_CAROLINA:
        return 0x597A;
    case LEAGUE_A_3:
        return 0x597B;
    }
    return 0;
}

// The text ID of the short form of that name.
int GetLeagueShortText(int league)
{
    switch (league) {
    case LEAGUE_SPECIAL:
        return 0x5CBC;
    case LEAGUE_AMERICAN:
        return 0x404D;
    case LEAGUE_NATIONAL:
        return 0x404E;
    case LEAGUE_INTERNATIONAL:
        return 0x404F;
    case LEAGUE_PACIFIC_COAST:
        return 0x4050;
    case LEAGUE_EASTERN:
        return 0x4051;
    case LEAGUE_SOUTHERN:
        return 0x4052;
    case LEAGUE_TEXAS:
        return 0x4053;
    case LEAGUE_CALIFORNIA:
        return 0x5976;
    case LEAGUE_CAROLINA:
        return 0x5977;
    case LEAGUE_A_3:
        return 0x5978;
    }
    return 0;
}

// The all-star team of a league. Any other league gets the American League's as well, so the first
// test changes nothing.
unsigned int GetAllStarTeam(int league)
{
    if (league == LEAGUE_AMERICAN)
        return HashTableKey(gAmericanLeagueName);
    else if (league == LEAGUE_NATIONAL)
        return HashTableKey(gNationalLeagueName);
    return HashTableKey(gAmericanLeagueName);
}

// The all-star team that it plays against. Here too the first test and the last line give the same.
unsigned int GetAllStarOpponent(int league)
{
    if (league == LEAGUE_AMERICAN)
        return HashTableKey(gNationalLeagueName);
    else if (league == LEAGUE_NATIONAL)
        return HashTableKey(gAmericanLeagueName);
    return HashTableKey(gNationalLeagueName);
}

// The games that a team plays in a season.
int GetLeagueGames(int league)
{
    switch (league) {
    case LEAGUE_AMERICAN:
        return 162;
    case LEAGUE_NATIONAL:
        return 162;
    case LEAGUE_INTERNATIONAL:
        return 144;
    case LEAGUE_PACIFIC_COAST:
        return 144;
    case LEAGUE_EASTERN:
        return 142;
    case LEAGUE_SOUTHERN:
        return 140;
    case LEAGUE_TEXAS:
        return 140;
    case LEAGUE_CALIFORNIA:
        return 140;
    case LEAGUE_CAROLINA:
        return 140;
    case LEAGUE_A_3:
        return 140;
    }
    return 0;
}

// The first and the last game of one half of a league's season.
void GetLeagueHalf(int league, int half, int* firstGame, int* lastGame)
{
    int games = GetLeagueGames(league);
    if (HasLeagueHalves(league) == 1) {
        if (half == 0) {
            *firstGame = 1;
            *lastGame = games / 2;
        } else {
            *firstGame = games / 2 + 1;
            *lastGame = games;
        }
    } else {
        if (half == 0) {
            *firstGame = 1;
            *lastGame = games;
        } else {
            *firstGame = games + 1;
            *lastGame = games + 1;
        }
    }
}

// Whether the best team that wins no division goes to the playoffs too.
int HasLeagueWildCard(int league)
{
    switch (league) {
    case LEAGUE_AMERICAN:
    case LEAGUE_NATIONAL:
    case LEAGUE_INTERNATIONAL:
        return 1;
    }
    return 0;
}

// Whether each half of the season has its own winners.
int HasLeagueHalves(int league)
{
    switch (league) {
    case LEAGUE_SOUTHERN:
    case LEAGUE_TEXAS:
    case LEAGUE_CALIFORNIA:
    case LEAGUE_CAROLINA:
    case LEAGUE_A_3:
        return 1;
    }
    return 0;
}

// Whether the winner of the first half can win the second one as well.
int CanWinBothHalves(int league)
{
    return league == LEAGUE_TEXAS;
}

// Whether each division has a wild card of its own.
int HasDivisionWildCards(int league)
{
    return league == LEAGUE_CALIFORNIA;
}

// The level that a division plays at.
int GetDivisionLevel(int division)
{
    return GetLeagueLevel(GetDivisionLeague(division));
}

// The league of a division.
int GetDivisionLeague(int division)
{
    int league = LEAGUE_AMERICAN;
    switch (division) {
    case DIVISION_AMERICAN_FIRST:
    case DIVISION_AMERICAN_SECOND:
    case DIVISION_AMERICAN_LAST:
        league = LEAGUE_AMERICAN;
        break;
    case DIVISION_NATIONAL_FIRST:
    case DIVISION_NATIONAL_SECOND:
    case DIVISION_NATIONAL_LAST:
        league = LEAGUE_NATIONAL;
        break;
    case DIVISION_INTERNATIONAL_FIRST:
    case DIVISION_INTERNATIONAL_SECOND:
    case DIVISION_INTERNATIONAL_LAST:
        league = LEAGUE_INTERNATIONAL;
        break;
    case DIVISION_PACIFIC_COAST_FIRST:
    case DIVISION_PACIFIC_COAST_SECOND:
    case DIVISION_PACIFIC_COAST_THIRD:
    case DIVISION_PACIFIC_COAST_LAST:
        league = LEAGUE_PACIFIC_COAST;
        break;
    case DIVISION_EASTERN_FIRST:
    case DIVISION_EASTERN_LAST:
        league = LEAGUE_EASTERN;
        break;
    case DIVISION_SOUTHERN_FIRST:
    case DIVISION_SOUTHERN_LAST:
        league = LEAGUE_SOUTHERN;
        break;
    case DIVISION_TEXAS_FIRST:
    case DIVISION_TEXAS_LAST:
        league = LEAGUE_TEXAS;
        break;
    case DIVISION_CALIFORNIA_FIRST:
    case DIVISION_CALIFORNIA_LAST:
        league = LEAGUE_CALIFORNIA;
        break;
    case DIVISION_CAROLINA_FIRST:
    case DIVISION_CAROLINA_LAST:
        league = LEAGUE_CAROLINA;
        break;
    case DIVISION_A_3_FIRST:
    case DIVISION_A_3_LAST:
        league = LEAGUE_A_3;
        break;
    case DIVISION_SPECIAL:
        league = LEAGUE_SPECIAL;
        break;
    }
    return league;
}

// The text ID of the name of a division.
int GetDivisionText(int division)
{
    switch (division) {
    case DIVISION_AMERICAN_FIRST:
        return 0x2EEC;
    case DIVISION_AMERICAN_SECOND:
        return 0x2EEB;
    case DIVISION_AMERICAN_LAST:
        return 0x2EEA;
    case DIVISION_NATIONAL_FIRST:
        return 0x2EEF;
    case DIVISION_NATIONAL_SECOND:
        return 0x2EEE;
    case DIVISION_NATIONAL_LAST:
        return 0x2EED;
    case DIVISION_INTERNATIONAL_FIRST:
        return 0x4024;
    case DIVISION_INTERNATIONAL_SECOND:
        return 0x4025;
    case DIVISION_INTERNATIONAL_LAST:
        return 0x4026;
    case DIVISION_PACIFIC_COAST_FIRST:
        return 0x4027;
    case DIVISION_PACIFIC_COAST_SECOND:
        return 0x4028;
    case DIVISION_PACIFIC_COAST_THIRD:
        return 0x4029;
    case DIVISION_PACIFIC_COAST_LAST:
        return 0x402A;
    case DIVISION_EASTERN_FIRST:
        return 0x402B;
    case DIVISION_EASTERN_LAST:
        return 0x402C;
    case DIVISION_SOUTHERN_FIRST:
        return 0x402D;
    case DIVISION_SOUTHERN_LAST:
        return 0x402E;
    case DIVISION_TEXAS_FIRST:
        return 0x402F;
    case DIVISION_TEXAS_LAST:
        return 0x4030;
    case DIVISION_CALIFORNIA_FIRST:
        return 0x5A44;
    case DIVISION_CALIFORNIA_LAST:
        return 0x5A45;
    case DIVISION_CAROLINA_FIRST:
        return 0x5A46;
    case DIVISION_CAROLINA_LAST:
        return 0x5A47;
    case DIVISION_A_3_FIRST:
        return 0x5A49;
    case DIVISION_A_3_LAST:
        return 0x5A48;
    }
    return 0;
}

// The games that a team of a division plays in a season.
int GetDivisionGames(int division)
{
    return GetLeagueGames(GetDivisionLeague(division));
}

// The first and the last game of one half of the season of a division.
void GetDivisionHalf(int division, int half, int* firstGame, int* lastGame)
{
    GetLeagueHalf(GetDivisionLeague(division), half, firstGame, lastGame);
}

// Whether each half of the season has its own winners in a division's league.
int HasDivisionHalves(int division)
{
    return HasLeagueHalves(GetDivisionLeague(division));
}

// Whether the winner of the first half can win the second one as well in a division's league.
int CanDivisionWinBothHalves(int division)
{
    return CanWinBothHalves(GetDivisionLeague(division));
}

// Whether the divisions of a division's league have wild cards of their own.
int HasDivisionWildCard(int division)
{
    return HasDivisionWildCards(GetDivisionLeague(division));
}

// The level of play that a set of statistics is for.
int GetStatSetLevel(int set)
{
    switch (set) {
    case STATS_LAST_YEAR:
    case STATS_THIS_YEAR:
        return kTeamLevelMajor;
    case STATS_AAA:
        return kTeamLevelAAA;
    case STATS_AA:
        return kTeamLevelAA;
    case STATS_A:
        return kTeamLevelA;
    }
    return kTeamLevelMajor;
}
