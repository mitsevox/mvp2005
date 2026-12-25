// seasonschedule.h: makes the schedules of a year, one for each level of play: spring training, the regular
// season, the games that break a tie and the rounds of the playoffs. The path and the names are ours.
#ifndef COMMON_DATABASE_SEASONSCHEDULE_H
#define COMMON_DATABASE_SEASONSCHEDULE_H

#include "common/database/leagues.h"
#include "common/database/seasoncalendar.h"

class cSplitSeasonStandings;
class cStandings;

// How long a playoff series can get. Two of them have five games, with the home games in another
// order.
enum eSeriesLength {
    kOneGame,
    kBestOfThree,
    kBestOfFive,
    kBestOfFiveSplit,
    kBestOfSeven
};

// Which part of the playoffs the majors are in.
enum ePlayoffStage {
    PLAYOFF_STAGE_DIVISION_SERIES = 1,
    PLAYOFF_STAGE_LEAGUE_SERIES,
    PLAYOFF_STAGE_WORLD_SERIES,
    PLAYOFF_STAGE_NONE = 9,
    PLAYOFF_STAGE_OVER
};

// Makes the schedules of a season and answers which part of the year they are for. The season has one.
class cSeasonSchedule {
public:
    cSeasonSchedule();
    ~cSeasonSchedule();

    // The schedules of the first year, of another year's spring training and of its regular season.
    void StartFirstYear();
    void SchedulePlayoffs();
    void ScheduleSpringTraining();
    void ScheduleRegularSeason();

    // Whether the standings of all four levels tell who comes to the playoffs.
    int IsRegularSeasonDecided(cStandings* majors, cStandings* tripleA, cStandings* doubleA, cStandings* singleA);
    // Whether the last round of the playoffs is over at every level.
    int ArePlayoffsDecided();
    int IsRainedOut(unsigned int league, int game);
    // Finds another day for a game and returns its new place in the schedule, or kNoGame.
    int MoveGame(int level, int game);

    bool IsRegularSeason();
    int IsPlayoffs();
    bool IsSpringTraining();
    // Schedules the games that break the ties of a season that ends. Returns whether there are any.
    int AddTieBreakers(int day);
    // The week of spring training, 0 to 3, or -1 before it.
    int GetSpringTrainingWeek(int day);

    // Takes the clubs off the games that a series does not need any more.
    void DropDecidedGames();
    int IsLastRound(int game, int level);
    // Whether a club wins its playoff series when it wins this game.
    int CanWinSeries(int game, int side, int level);
    int GetPlayoffStage();

private:
    enum { kMaxGames = 8 };

    void MakeSpringTraining(int year);
    void MakeRegularSeason(int year);
    void SetAllStarTeams(DatabasePairedRowArray* schedule, int year);

    int IsMajorSeasonDecided(cStandings* standings);
    int IsTripleASeasonDecided(cStandings* standings);
    int IsDoubleASeasonDecided(cSplitSeasonStandings* standings);
    int IsSingleASeasonDecided(cSplitSeasonStandings* standings);

    int IsLastRoundOver(int level);
    int IsWorldSeriesOver();
    int IsTripleAFinalOver();
    int IsDoubleAFinalOver();
    int IsSingleAFinalOver();

    // The first Sundays from March 1 and from March 29 on.
    int GetFirstSpringDay(unsigned short year);
    int GetOpeningDay(unsigned short year);

    void MakeFirstRound(cStandings* majors, cStandings* tripleA, cSplitSeasonStandings* doubleA,
                        cSplitSeasonStandings* singleA);
    void AddDivisionSeries(cStandings* standings);
    void AddTripleASeries(cStandings* standings);
    void AddSplitSeasonSeries(int level, cSplitSeasonStandings* standings);
    void AddHalfWinnerSeries(eLeague league, cSplitSeasonStandings* standings);
    void AddDivisionFinals(eLeague league, cSplitSeasonStandings* standings);

    void AddNextRound(int level, int day);
    void SetSeriesDates(int day, int time, int game, int length, int level);

    void BreakDivisionTie(cStandings* standings, eDivision division);
    void BreakWildCardTie(cStandings* standings, eLeague league);
    void BreakDoubleATie(cSplitSeasonStandings* standings, eDivision division);
    void BreakEasternTie(cSplitSeasonStandings* standings, eDivision division);
    void BreakTexasTie(cSplitSeasonStandings* standings, eDivision division);
    void BreakSouthernTie(cSplitSeasonStandings* standings, eDivision division);
    void BreakSingleATie(cSplitSeasonStandings* standings, eDivision division);
    void BreakSecondHalfTie(cSplitSeasonStandings* standings, eDivision division);
    void BreakDivisionWildCardTie(cSplitSeasonStandings* standings, eDivision division);
    // Puts the games that break ties on the day after the last one.
    void DateTieBreakers(DatabaseTeamLevel level);

    // Whether a club that wins this game has more than half the games of its series.
    int CanWinMajorSeries(unsigned int game, int side);
    int CanWinTripleASeries(unsigned int game, int side);
    int CanWinDoubleASeries(unsigned int game, int side);
    int CanWinSingleASeries(unsigned int game, int side);
    // The club that has won the series that starts with a game, or 0. The games after the last one that it
    // needed lose their clubs.
    unsigned int GetSeriesWinner(unsigned int game, int length, int level);

    int AddMajorTieBreakers();
    int AddTripleATieBreakers();
    int AddDoubleATieBreakers();
    int AddSingleATieBreakers();

    void AddNextMajorRound(int day);
    void AddNextTripleARound(int day);
    void AddNextDoubleARound(int day);
    void AddNextSingleARound(int day);

    void AddLeagueDivisionSeries(unsigned int first, unsigned int second, unsigned int third,
                                 unsigned int wildCard);
    void AddPlayoffSeries(int level, int length, unsigned int higher, unsigned int lower, int isTieBreaker);
    int GetGames(int length) const;

    static cSeasonSchedule* sInstance;
    static int sNumInstances;

    cDatabaseTableManager* mManager;                      // 0x00
    // The most games of a series, for each round.
    int mTieBreakerGames;                                 // 0x04 read by nothing
    int mDivisionSeriesGames;                             // 0x08 the majors
    int mLeagueSeriesGames;                               // 0x0C
    int mWorldSeriesGames;                                // 0x10
    int mTripleAGames;                                    // 0x14 both rounds
    int mDoubleAGames;                                    // 0x18 both rounds, but for one final
    int mTexasFinalGames;                                 // 0x1C
    int mSingleAGames;                                    // 0x20 the first two rounds
    int mSingleAFinalGames;                               // 0x24
    DatabasePairedRowArray* mSchedules[kTeamLevelCount];  // 0x28
};

// A team and the number that decides its place in the playoffs.
struct cSeededTeam {
    unsigned int mTeam;
    float mValue;
};

int CompareSeededTeams(const void* first, const void* second);

#endif
