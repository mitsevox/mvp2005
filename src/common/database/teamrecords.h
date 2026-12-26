// teamrecords.h: what the teams have won and lost, their standings, and the teams in order. The
// file and class names are ours.
#ifndef TEAMRECORDS_H
#define TEAMRECORDS_H

#include "common/database/ingamedata/ingameteam.h"
#include "common/database/picklist.h"
#include "common/database/standings.h"

struct cTeamRecord {
    int mWins;
    int mLosses;
};

// The records of a team that the standings screen shows.
struct cTeamRecords {
    cTeamRecord mLastTen;       // 0x00
    cTeamRecord mHome;          // 0x08
    cTeamRecord mRoad;          // 0x10
    cTeamRecord mDivisions[3];  // 0x18 against each division of the team's own league
};

// What a team can lead its league in.
enum eLeagueLead {
    kLeadWins,
    kLeadRuns,
    kLeadFewestRunsAllowed,
    kLeadHomeWins,
    kLeadRoadWins,
    kLeadHomeRuns,
    kLeadBattingAverage,
    kLeadSteals,
    kLeadSaves,
    kLeadStrikeouts,
    kLeadFewestErrors,
    kLeadCompleteGames,
    kLeadShutouts
};

// The wins and losses in the games that cSeasonCalendar::FindGame finds with these arguments. A
// count of 0 takes all of them.
void GetTeamRecord(int* wins, int* losses, float* share, unsigned int game, int search, unsigned int team,
                   int opponents, int side, unsigned int opponent, int division, int count);
int CountHomeWins(unsigned int team);
int CountRoadWins(unsigned int team);
void GetRivalSeries(unsigned int team, int* series, int* won, int* lost);
int CountRivalSeriesWon(unsigned int team);
int LeadsLeague(int team, int lead);
void GetTeamRecords(unsigned int team, unsigned int game, cTeamRecords* records);

// The round of a level's playoffs that is played now, or -1 in the regular season.
int GetPlayoffRound(int level);
int IsPlayoffRoundOver(int level);
// What is decided for a club in the playoffs or, before them, in its division (eDivisionRace).
int GetPlayoffStatus(unsigned int team, int level);

// The team an organization has at a level, and whether a team is one of its four.
int GetAffiliate(int organization, unsigned int level);
int IsAffiliate(unsigned int organization, unsigned int team);
// Whether a club belongs to an organization. The screens that ask pass the user's.
inline bool IsUserTeam(unsigned int organization, unsigned int team)
{
    if (IsAffiliate(organization, team))
        return true;
    return false;
}

// The standings of one division, by its number. The leagues that play their season in two halves
// have standings for each.
cDivisionStandings& GetDivisionStandings(int division, int isFirstHalf);
// The clubs that won neither half, in the one league that has a wild card by division, or 0.
cDivisionStandings* GetWildCardStandings(int division);
// The race for the wild card in a league, or 0 for a league without one.
cWildCardStandings* GetWildCardRace(int league);
int IsSecondHalf(int level);

// Teams in order, by wins, by strength or by payroll. A front office plans by the sixth of the
// order its team is in, the team's tier.
class cTeamRanking {
public:
    enum { kNumTiers = 6 };

    // A set of teams, as ListTeams takes it (eTeamSet).
    cTeamRanking(unsigned int teams);
    ~cTeamRanking();

    // Writes the tier of each team to the database.
    void StoreTiers(int isStrength) const;

    void SortByWins(int thisSeason);
    void SortByStrength();
    void SortByPayroll();

    int GetTier(int team) const;
    // The last team of a tier.
    int GetLastTeam(int tier) const;

private:
    unsigned int GetPlace(int team) const;
    void Sort();

    cTeamList<130> mTeams;  // 0x000
    float mValues[126];     // 0x220
};

#endif
