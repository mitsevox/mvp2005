// teamrecords.h: what the teams have won and lost, their standings, and the teams in order. The file
// and class names are ours.
#ifndef TEAMRECORDS_H
#define TEAMRECORDS_H

#include "common/database/ingamedata/ingameteam.h"
#include "common/database/picklist.h"

// The standings of one level of play. In progress.
class DatabaseStandings {
public:
    char mPad000[0xDBC];
    virtual void Unk08();
    virtual void Unk10();
    virtual void Unk18();
    virtual const cStandingList& GetDivision(int division);
    virtual const cStandingList& GetLeague(int league);
    virtual void Unk30();
    virtual void Unk38();
    // Of the two halves of a season that is played in two.
    virtual const cStandingList& GetFirstHalf(int division);
    virtual const cStandingList& GetSecondHalf(int division);
    virtual const cStandingList& GetWildCard(int division);
};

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

// The playoff round a series belongs to, or -1 in the regular season.
int GetPlayoffRound(int series);

// The team an organization has at a level, and whether a team is one of its four.
int GetAffiliate(int organization, unsigned int level);
int IsAffiliate(unsigned int organization, unsigned int team);

// The standings of one division, by its number. The leagues that play their season in two halves
// have standings for each.
const cStandingList& GetDivisionStandings(int division, int isFirstHalf);
const cStandingList* GetWildCardStandings(int division);
const cStandingList* GetLeagueStandings(int league);
int IsSecondHalf(int level);

// Teams in order, by wins, by strength or by payroll. A front office plans by the sixth of the order
// its team is in, the team's tier.
class cTeamRanking {
public:
    enum { kNumTiers = 6 };

    // A set of teams, as fn_805371C4 takes it.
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
    float mValues[130];     // 0x220
};

#endif
