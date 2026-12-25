// seasoncalendar.h: the season's calendar: every game of the four levels of play, in the order they
// are played. The file and class names are ours.
#ifndef SEASONCALENDAR_H
#define SEASONCALENDAR_H

#include "common/database/databasepairedrows.h"

class cDatabaseTableManager;

// The four levels of an organization. Counting stops one past the last.
enum DatabaseTeamLevel {
    kTeamLevelMajor,
    kTeamLevelAAA,
    kTeamLevelAA,
    kTeamLevelA,
    kTeamLevelCount
};

inline DatabaseTeamLevel& operator++(DatabaseTeamLevel& level)
{
    level = level > kTeamLevelA ? level : (DatabaseTeamLevel)(level + 1);
    return level;
}

// The way a search of the calendar goes.
enum eGameSearch {
    kSearchForward,  // from the game on
    kSearchBackward  // from the game before it
};

// The games a search looks at.
enum eGameState {
    kGamePlayed,
    kGameNotPlayed,
    kGameAnyState
};

// The opponents a search looks at.
enum eGameOpponent {
    kOpponentAny,
    kOpponentRival,
    kOpponentSameDivision,
    kOpponentInDivision,
    kOpponentTeam
};

// How a series of games between two teams ended.
enum eSeriesResult {
    kSeriesHomeSwept,
    kSeriesAwaySwept,
    kSeriesSplit,
    kSeriesNotFinished
};

const int kNoGame = -1;
const int kLevelOfTeam = 4;  // FindGame: the level the team plays at
const int kNoDivision = 26;

// What one team did in the games against another. Both count when teams are level in the standings.
struct cHeadToHeadRecord {
    cHeadToHeadRecord() : mRuns(0), mRunsAllowed(0), mWinsAgainst(0), mRunsAgainst(0) {}

    unsigned int mTeam;            // 0x0
    unsigned short mRuns;          // 0x4 in all games
    unsigned short mRunsAllowed;   // 0x6
    unsigned short mWinsAgainst;   // 0x8 against the other team
    unsigned short mRunsAgainst;   // 0xA
};

class cSeasonCalendar {
public:
    cSeasonCalendar(cDatabaseTableManager* manager);

    // Takes the schedules from the database.
    void SetSchedules(cDatabaseTableManager* manager);

    // The next or the last game that fits, or kNoGame. Without a team every game fits.
    int FindGame(unsigned int game, int search, int state, int level, unsigned int team, int opponents,
                 int side, unsigned int opponent, int division) const;
    int IsTeamInGame(int level, unsigned int game, unsigned int team) const;
    // The side a team plays on, or NUM_TEAM_SIDES when it is not in the game.
    int GetSide(int level, unsigned int game, unsigned int team) const;
    unsigned int GetOpponent(int level, unsigned int game, unsigned int team) const;
    void AddHeadToHead(int level, cHeadToHeadRecord* first, cHeadToHeadRecord* second) const;
    int DidWin(unsigned int game, unsigned int team) const;

    // The first and the last game of a day, or kNoGame.
    int FindFirstGame(int day, int level) const;
    int FindLastGame(int day, int level) const;
    int CountGames(int day, int level) const;
    int IsLastDayOfMonth(int day, int level) const;
    int IsDayPlayed(int day, int level) const;

    int HasAllStarGame(int day, int level) const;
    int IsAllStarGame(unsigned int game, int level) const;
    int IsAllStarGame(const DatabasePairedRowArray* schedule, unsigned int game) const;
    int FindAllStarGame(int level) const;

    int ListGames(int day, int* games, int unused, int level) const;
    int ListGamesPlayed(unsigned int game, unsigned int team, int* games, int limit) const;
    void GetMonthRecord(unsigned int team, int month, int* wins, int* losses) const;
    int ListMonthGames(unsigned int team, int* games, int limit, int month) const;
    int GetSeriesResult(int* game, int level) const;
    int CountGamesBefore(unsigned int game, unsigned int team) const;
    int CountGames(unsigned int team) const;
    unsigned int GetStartingPitcher(unsigned int game, unsigned int team, int unused) const;
    int IsNextGameDay(int day, unsigned int organization) const;

    int HasGame(int day, unsigned int team) const;
    int FindGame(int day, unsigned int team) const;
    int CountGamesLeft(unsigned int team) const;

    int GetFirstDay() const;
    bool IsFirstDay(int day) const { return day == GetFirstDay(); }
    int GetLastDay() const;
    int GetSeasonLength(int side) const;

private:
    int AddAllStarGame(int month, int* games, int count, int limit, int level) const;

    DatabasePairedRowArray* mSchedules[kTeamLevelCount];  // 0x00
    unsigned int mAllStarTeams[8];                        // 0x10 two for each level
};

// How long a playoff series can get. Two of them have five games, with the home games in another
// order.
enum eSeriesLength {
    kOneGame,
    kBestOfThree,
    kBestOfFive,
    kBestOfFiveSplit,
    kBestOfSeven
};

// Makes the schedules of a season. In progress: only the playoffs are known.
class cScheduleBuilder {
public:
    void AddPlayoffSeries(int level, int length, unsigned int higher, unsigned int lower, int flag);

private:
    enum { kMaxGames = 8 };

    int GetGames(int length) const;

    cDatabaseTableManager* mManager;                      // 0x00
    char mPad04[0x24];
    DatabasePairedRowArray* mSchedules[kTeamLevelCount];  // 0x28
};

// A team and the number that decides its place in the playoffs.
struct cSeededTeam {
    unsigned int mTeam;
    float mValue;
};

int CompareSeededTeams(const void* first, const void* second);

#endif
