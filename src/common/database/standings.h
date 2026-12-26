// standings.h: the standings of the league: who leads each division and the race for the wild card,
// for each of the four levels of play. The names are ours (evidence.tsv).
#ifndef STANDINGS_H
#define STANDINGS_H

#include "common/database/picklist.h"

class cDatabaseTableManager;
class cSeasonCalendar;

// One club's place in the race for the wild card.
struct cWildCardStanding {
    int operator==(const cWildCardStanding& other) const
    {
        int isSameRecord = mWins == other.mWins && mLosses == other.mLosses;
        return other.mTeam == mTeam && isSameRecord;
    }

    int CountPlayed() const { return mWins + mLosses; }
    // The share of its games that it won.
    float GetShare() const
    {
        return (float)CountPlayed() > 0.0f ? mWins / (float)CountPlayed() : 0.0f;
    }

    unsigned int mTeam;  // 0x00
    int mGames;          // 0x04 that it plays in the season, or in one half of it
    int mWins;           // 0x08
    int mLosses;         // 0x0C
    float mGamesBehind;  // 0x10
    int mRuns;           // 0x14 the last two are not set in a wild card race of a league
    int mRunsAllowed;    // 0x18
};

// What the next game can decide for a club. Each has its own number in the tuning of the momentum.
enum eDivisionRace {
    RACE_OPEN,
    RACE_FACING_ELIMINATION,
    RACE_ELIMINATED,
    RACE_CLINCHING_GAME,
    RACE_CLINCHED
};

// The place in the playoffs that a club has won.
enum ePlayoffPlace {
    PLAYOFFS_NOT_IN = -1,
    PLAYOFFS_DIVISION_WINNER,    // of the season or of a half of it
    PLAYOFFS_WILD_CARD,          // of its league
    PLAYOFFS_DIVISION_WILD_CARD, // of its division
    // It is in, but not known as what. In the Eastern League the second club of a division stays
    // so, and after a tie the first one too.
    PLAYOFFS_PLACE_OPEN
};

// Whether a club can still be caught by another, for GetChase.
enum eChase {
    CHASE_OVER,    // it can't
    CHASE_LAST,    // it can, and one more game that goes its way ends that
    CHASE_OPEN
};

// Which of two clubs is done first, for CompareLastGames.
enum eLastGames {
    LAST_GAMES_UNDECIDED,
    LAST_GAMES_FIRST_EARLIER,
    LAST_GAMES_SECOND_EARLIER,
    LAST_GAMES_FIRST_WON, // both played the same game, and the first club won it
    LAST_GAMES_SECOND_WON
};

// One club's place in its division.
struct cDivisionStanding : public cWildCardStanding {
    int operator==(const cDivisionStanding& other) const
    {
        return other.mPlayoffPlace == mPlayoffPlace && mRace == other.mRace && cWildCardStanding::operator==(other);
    }

    int mPlayoffPlace;  // 0x1C ePlayoffPlace
    int mRace;          // 0x20 eDivisionRace
};

// Clubs in order, best first, with up to two that are left out of the count.
template <class T>
class cStandingList : public cPickListBase<T> {
public:
    cStandingList(T* values, unsigned int capacity)
        : cPickListBase<T>(values, capacity), mSkipped(mSkippedStorage, 2)
    {
    }
    virtual ~cStandingList() {}

    virtual void ClearSkipped() { mSkipped.Clear(); }
    // Leaves a club out from now on.
    virtual void Skip(unsigned int team)
    {
        if (mSkipped.Find(team) == -1)
            mSkipped.Append(team);
    }
    virtual unsigned int CountSkipped() { return mSkipped.GetCount(); }
    // Whether the club in a place counts.
    virtual int IsCounted(unsigned int index)
    {
        const T& standing = mValues[index];
        for (unsigned int i = 0; i < mSkipped.GetCount(); ++i) {
            if (standing.mTeam == mSkipped[i])
                return 0;
        }
        return 1;
    }
    virtual unsigned int CountCounted()
    {
        unsigned int count = 0;
        unsigned int i = 0;
        while (i < mCount) {
            if (IsCounted(i++) == 1)
                ++count;
        }
        return count;
    }
    // The place of one of the clubs that count, and a new value for it.
    virtual T& GetCounted(unsigned int place)
    {
        unsigned int count = 0;
        for (unsigned int i = 0; i < mCount; ++i) {
            if (IsCounted(i) == 1 && count++ >= place)
                return mValues[i];
        }
        return mValues[0];
    }
    virtual void SetCounted(unsigned int place, T standing)
    {
        unsigned int count = 0;
        for (unsigned int i = 0; i < mCount; ++i) {
            if (IsCounted(i) == 1 && count++ >= place) {
                Set(i, standing);
                break;
            }
        }
    }

    // The place of a club, or -1.
    int FindTeam(int team) const
    {
        for (unsigned int i = 0; i < mCount; ++i) {
            if (mValues[i].mTeam == team)
                return i;
        }
        return -1;
    }

private:
    cPickListBase<int> mSkipped; // 0x14
    int mSkippedStorage[2];      // 0x28
};

typedef cStandingList<cDivisionStanding> cDivisionStandings;
typedef cStandingList<cWildCardStanding> cWildCardStandings;

// Such a list with room for its clubs.
template <class T, int N>
struct cStandingStorage {
    inline cStandingStorage();

    cStandingList<T> mList;  // 0x00
    T mClubs[N];             // 0x30
};

// The clubs that a wild card race lists.
enum { kNumWildCardClubs = 4 };
typedef cStandingStorage<cDivisionStanding, 8> cDivisionStorage;
typedef cStandingStorage<cWildCardStanding, kNumWildCardClubs> cWildCardStorage;

// The standings of one level of play. The functions are in tourneylogic_all.
class cStandings {
public:
    enum {
        NUM_DIVISIONS = 9,
        NUM_WILD_CARD_RACES = 3,
        NUM_LEAGUE_DIVISIONS = 3 // in a league with a wild card race
    };

    cStandings(int level, cDatabaseTableManager* manager, cSeasonCalendar* calendar)
        : mLevel(level), mManager(manager), mCalendar(calendar)
    {
        Clear();
    }
    virtual ~cStandings() {}
    virtual void Clear();
    // Works the standings out from the season's games.
    virtual void Update() = 0;
    virtual cDivisionStandings* GetDivision(int division) = 0;
    virtual cWildCardStandings* GetWildCardRace(int league) = 0;
    virtual void UpdateDivision(cPickList<int>* teams, int division);
    virtual void UpdateWildCardRace(int league);

    // What a club's next game can decide in its division, or what is decided (eDivisionRace).
    int GetStatus(int division, unsigned int team);
    // How many games it is behind the first of its division.
    float GetGamesBehind(int division, unsigned int team);

    // The parts of UpdateDivision and UpdateWildCardRace.
    void FillDivision(cDivisionStandings* standings, cPickList<int>* teams, int division);
    void SortDivision(cDivisionStandings* standings);
    void UpdateEasternDivision(int division);
    int GetChase(const cWildCardStanding& leader, const cWildCardStanding& chaser);
    int IsBehind(const cWildCardStanding& first, const cWildCardStanding& second);
    int CompareLastGames(const cWildCardStanding& first, const cWildCardStanding& second);
    int LosesTiebreak(const cDivisionStanding& first, const cDivisionStanding& second, int division);
    unsigned int CountGamesLeft(unsigned int team);

    int mLevel;                                         // 0x000
    cDatabaseTableManager* mManager;                    // 0x004
    cSeasonCalendar* mCalendar;                         // 0x008
    cDivisionStorage mDivisions[NUM_DIVISIONS];         // 0x00C
    cWildCardStorage mWildCards[NUM_WILD_CARD_RACES];   // 0xBDC
};

template <class T, int N>
inline cStandingStorage<T, N>::cStandingStorage() : mList(mClubs, N)
{
}

// The majors. A division's number runs on from level to level; theirs are the first six.
class cMajorLeagueStandings : public cStandings {
public:
    cMajorLeagueStandings(cDatabaseTableManager* manager, cSeasonCalendar* calendar)
        : cStandings(0, manager, calendar)
    {
    }
    virtual ~cMajorLeagueStandings() {}
    virtual void Update();
    virtual cDivisionStandings* GetDivision(int division) { return &mDivisions[division].mList; }
    virtual cWildCardStandings* GetWildCardRace(int league) { return &mWildCards[league].mList; }
};

// Triple-A, from division 6 and wild card race 2 on.
class cTripleAStandings : public cStandings {
public:
    cTripleAStandings(cDatabaseTableManager* manager, cSeasonCalendar* calendar)
        : cStandings(1, manager, calendar)
    {
    }
    virtual ~cTripleAStandings() {}
    virtual void Update();
    virtual cDivisionStandings* GetDivision(int division)
    {
        int index = division - 6;
        return &mDivisions[index].mList;
    }
    virtual cWildCardStandings* GetWildCardRace(int league)
    {
        int index = league - 2;
        return &mWildCards[index].mList;
    }
};

// A level that plays its season in two halves, with standings for each of them. In one league of
// Single-A the clubs of a division that won neither half race for a wild card.
class cSplitSeasonStandings : public cStandings {
public:
    cSplitSeasonStandings(int level, cDatabaseTableManager* manager, cSeasonCalendar* calendar)
        : cStandings(level, manager, calendar)
    {
        Clear();
    }
    virtual ~cSplitSeasonStandings() {}
    virtual void Clear();
    virtual cDivisionStandings* GetDivision(int division) { return GetFirstHalf(division); }
    virtual void UpdateDivision(cPickList<int>* teams, int division);
    virtual cDivisionStandings* GetFirstHalf(int division) = 0;
    virtual cDivisionStandings* GetSecondHalf(int division) = 0;
    virtual cDivisionStandings* GetWildCard(int division) = 0;
    virtual void UpdateFirstHalf(cPickList<int>* teams, int division);
    virtual void UpdateSecondHalf(cPickList<int>* teams, int division);
    virtual void UpdateHalf(cPickList<int>* teams, int division, int half, cDivisionStandings* standings);
    virtual void UpdateWildCard(cPickList<int>* teams, int division);
    virtual void FillWildCard(cPickList<int>* teams, int division, cDivisionStandings* standings,
                              cDivisionStandings* secondHalf);

    // The same as GetStatus for the second half of the season.
    int GetSecondHalfStatus(int division, unsigned int team);
    // The parts of UpdateHalf.
    void FillHalf(cDivisionStandings* standings, cPickList<int>* teams, int division, int half);
    void SettleHalf(int league, int half, cDivisionStanding& first, cDivisionStanding& second);

    cDivisionStorage mSecondHalf[NUM_DIVISIONS];          // 0x0DC0 the first half's are in mDivisions
    cDivisionStorage mDivisionWildCards[NUM_DIVISIONS];   // 0x1990
};

// Double-A, from division 13 on. It has no wild card.
class cDoubleAStandings : public cSplitSeasonStandings {
public:
    cDoubleAStandings(cDatabaseTableManager* manager, cSeasonCalendar* calendar)
        : cSplitSeasonStandings(2, manager, calendar)
    {
    }
    virtual ~cDoubleAStandings() {}
    virtual void Update();
    virtual cWildCardStandings* GetWildCardRace(int) { return 0; }
    virtual cDivisionStandings* GetFirstHalf(int division)
    {
        int index = division - 13;
        return &mDivisions[index].mList;
    }
    virtual cDivisionStandings* GetSecondHalf(int division)
    {
        int index = division - 13;
        return &mSecondHalf[index].mList;
    }
    virtual cDivisionStandings* GetWildCard(int) { return 0; }
};

// Single-A, from division 19 on. It has no wild card for a whole league.
class cSingleAStandings : public cSplitSeasonStandings {
public:
    cSingleAStandings(cDatabaseTableManager* manager, cSeasonCalendar* calendar)
        : cSplitSeasonStandings(3, manager, calendar)
    {
    }
    virtual ~cSingleAStandings() {}
    virtual void Update();
    virtual cWildCardStandings* GetWildCardRace(int) { return 0; }
    virtual cDivisionStandings* GetFirstHalf(int division)
    {
        int index = division - 19;
        return &mDivisions[index].mList;
    }
    virtual cDivisionStandings* GetSecondHalf(int division)
    {
        int index = division - 19;
        return &mSecondHalf[index].mList;
    }
    virtual cDivisionStandings* GetWildCard(int division)
    {
        int index = division - 19;
        return &mDivisionWildCards[index].mList;
    }
};

// The part of a normal distribution between its middle and a number of standard deviations from it.
float GetNormalArea(float deviations);

#endif
