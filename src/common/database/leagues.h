// leagues.h: the levels of play, the leagues of each level and their divisions: which belongs to
// which, what they are called and how their seasons go. The path is ours. The names of the minor
// leagues come from the length and the form of their seasons.
#ifndef COMMON_DATABASE_LEAGUES_H
#define COMMON_DATABASE_LEAGUES_H

// A league, as TEAM_LEAGUE has it. The all-star and other special teams share the last one.
enum eLeague {
    LEAGUE_AMERICAN,
    LEAGUE_NATIONAL,
    LEAGUE_INTERNATIONAL,
    LEAGUE_PACIFIC_COAST,
    LEAGUE_EASTERN,
    LEAGUE_SOUTHERN,
    LEAGUE_TEXAS,
    LEAGUE_CALIFORNIA,
    LEAGUE_CAROLINA,
    LEAGUE_A_3,
    LEAGUE_SPECIAL,
    NUM_LEAGUES
};

// The next league; stops at NUM_LEAGUES.
inline eLeague& operator++(eLeague& league)
{
    league = league < NUM_LEAGUES ? eLeague(league + 1) : league;
    return league;
}

// The divisions, as TEAM_DIVISION has them, three in most of the higher leagues and two in the
// others. FIRST and LAST are the ones of each league.
enum eDivision {
    DIVISION_AMERICAN_FIRST = 0,
    DIVISION_AMERICAN_SECOND = 1,
    DIVISION_AMERICAN_LAST = 2,
    DIVISION_NATIONAL_FIRST = 3,
    DIVISION_NATIONAL_SECOND = 4,
    DIVISION_NATIONAL_LAST = 5,
    DIVISION_INTERNATIONAL_FIRST = 6,
    DIVISION_INTERNATIONAL_SECOND = 7,
    DIVISION_INTERNATIONAL_LAST = 8,
    DIVISION_PACIFIC_COAST_FIRST = 9,
    DIVISION_PACIFIC_COAST_SECOND = 10,
    DIVISION_PACIFIC_COAST_THIRD = 11,
    DIVISION_PACIFIC_COAST_LAST = 12,
    DIVISION_EASTERN_FIRST = 13,
    DIVISION_EASTERN_LAST = 14,
    DIVISION_SOUTHERN_FIRST = 15,
    DIVISION_SOUTHERN_LAST = 16,
    DIVISION_TEXAS_FIRST = 17,
    DIVISION_TEXAS_LAST = 18,
    DIVISION_CALIFORNIA_FIRST = 19,
    DIVISION_CALIFORNIA_LAST = 20,
    DIVISION_CAROLINA_FIRST = 21,
    DIVISION_CAROLINA_LAST = 22,
    DIVISION_A_3_FIRST = 23,
    DIVISION_A_3_LAST = 24,
    DIVISION_SPECIAL = 25,
    NUM_DIVISIONS
};

// The next division; stops at NUM_DIVISIONS.
inline eDivision& operator++(eDivision& division)
{
    division = division < NUM_DIVISIONS ? eDivision(division + 1) : division;
    return division;
}

// A level of play: its leagues and divisions, its name, and the column of an organization
// (eOrgAttrib) that holds its team there. The set of statistics is a DatabaseStatSet or, below the
// majors, the one after those two for the level.
void GetLevelLeagues(int level, eLeague* first, eLeague* last);
void GetLevelDivisions(int level, int* first, int* last);
int GetLevelText(int level);
int GetLevelTeamField(int level);
int GetLevelStatSet(int level, int isThisYear);
int GetStatSetLevel(int set);
int HasLevelDivisionWildCards(int level);

// A league: its level, its divisions, its name and the short form of that.
int GetLeagueLevel(int league);
void GetLeagueDivisions(int league, eDivision* first, eDivision* last);
int GetLeagueText(int league);
int GetLeagueShortText(int league);
// The all-star team of a league, and the one it plays against.
unsigned int GetAllStarTeam(int league);
unsigned int GetAllStarOpponent(int league);
// The games a team of the league plays in a season, and the first and the last of them in one half
// of it. In a league without halves the first half is the whole season.
int GetLeagueGames(int league);
void GetLeagueHalf(int league, int half, int* firstGame, int* lastGame);
int HasLeagueWildCard(int league);
int HasLeagueHalves(int league);
int CanWinBothHalves(int league);
int HasDivisionWildCards(int league);

// A division: its level, its league and its name. The rest answers for the league.
int GetDivisionLevel(int division);
int GetDivisionLeague(int division);
int GetDivisionText(int division);
int GetDivisionGames(int division);
void GetDivisionHalf(int division, int half, int* firstGame, int* lastGame);
int HasDivisionHalves(int division);
int CanDivisionWinBothHalves(int division);
int HasDivisionWildCard(int division);

#endif
