// playoffs.h: the series of the playoffs, which are read back from the season's schedule. The path
// and the names are ours.
#ifndef COMMON_DATABASE_PLAYOFFS_H
#define COMMON_DATABASE_PLAYOFFS_H

#include "common/database/leagues.h"

// The rounds. Triple-A and Double-A have no first round of their own and start with the second.
enum ePlayoffRound {
    PLAYOFF_ROUND_NONE = -1, // the playoffs have not begun
    PLAYOFF_ROUND_DIVISION,
    PLAYOFF_ROUND_LEAGUE,
    PLAYOFF_ROUND_FINAL,
    PLAYOFF_ROUND_OVER,
    PLAYOFF_ROUND_UNKNOWN = 5 // of a level that is none
};

// One series between two clubs.
class cPlayoffSeries {
public:
    enum { kMaxGames = 7 };

    cPlayoffSeries();

    void Reset();
    void SetUp(const eLeague& league, int round)
    {
        mLeague = league;
        mRound = round;
    }
    // The league that plays the series.
    eLeague GetLeague() const { return mLeague; }
    // The clubs, as the series' first game has them.
    unsigned int GetHomeTeam() const;
    unsigned int GetAwayTeam() const;
    // The club that has won more games, and the other one. Only right once the series is over.
    unsigned int GetWinner(unsigned int* loser) const;
    int IsOver() const;
    void CountWins(int* home, int* away) const;
    void AddGame(int game);
    // The place of one of its games in the schedule, or -1.
    int GetGame(int index) const { return mGames[index]; }

    eLeague mLeague;       // 0x0
    int mRound;            // 0x4 an ePlayoffRound
    int mNumGames;         // 0x8 on the schedule
    int mGames[kMaxGames]; // 0xC their places in the schedule
};

// The most series that a level plays in one round.
enum { kMaxPlayoffSeries = 12 };

int GetFirstPlayoffRound(int level);
// Reads the series of a level's round from the schedule and returns how many there are.
int ListPlayoffSeries(int round, cPlayoffSeries* series, int count, int level);
// The series that a club plays in a round, and its place among them.
int FindPlayoffSeries(cPlayoffSeries* series, int* index, int round, unsigned int team);
int CountPlayoffGames(int round, int level);
int GetNumLeagueSeries(int round);
int GetNumPlayoffSeries(int round, int level);
int GetPlayoffSeriesLength(int round, int league);
// Whether an organization's major league club has won the World Series.
int IsWorldChampion(unsigned int organization);

#endif
