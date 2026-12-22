// pitchlog.h: every pitch and plate appearance of a game, for the code that looks back at them: the
// batter's guess at the next pitch, the pitcher's choice of one and the commentary. The file and its
// names are ours.
#ifndef COMMON_DATABASE_INGAMEDATA_PITCHLOG_H
#define COMMON_DATABASE_INGAMEDATA_PITCHLOG_H

#include "common/database/ingamedata/backend.h"
#include "realcore/realmath.h"

class cPitchReleasedEvent;
class cPlayer;
class cTPScene;

// The scene of the game being played, or 0 when what is played is not a whole game.
cTPScene* GetGameScene();

// What a pitch came to. The words after "PITCH_" are EA's (the text table at 0x805B4644).
enum PitchResult {
    PITCH_NONE = 0,
    PITCH_UNINITIALIZED = 1,
    PITCH_STRIKE = 2,
    PITCH_STRIKESWING = 3,
    PITCH_BALL = 4,
    PITCH_CONTACT_FOUL = 5,
    PITCH_CONTACT_FAIR = 6
};

// What a plate appearance came to. These words are EA's too (0x805B4698).
enum PlayResult {
    PLAY_NONE = 0,
    PLAY_ERROR = 1,
    PLAY_FOUL = 2,
    PLAY_FLYBALL = 3,
    PLAY_GROUNDOUT = 4,
    PLAY_FIELDERS_CHOICE = 5,
    PLAY_DOUBLE_PLAY = 6,
    PLAY_FOUL_OUT = 7,
    PLAY_SINGLE = 8,
    PLAY_DOUBLE = 9,
    PLAY_TRIPLE = 10,
    PLAY_HOME_RUN = 11,
    PLAY_WALK = 12,
    PLAY_INTENTIONAL_WALK = 13,
    PLAY_HIT_BY_PITCH = 14,
    PLAY_STRIKEOUT = 15,
    PLAY_SACRIFICE_HIT = 16,
    PLAY_UMPIRE_RULING = 17
};

// One pitch.
struct cPitchRecord {
    void Clear();

    int mPitcherID;               // 0x00
    int mBatterID;                // 0x04
    COORD2 mLocation;             // 0x08 where it crossed the plate: 1.0 is the edge of the zone
    unsigned int mSide : 1;       // 0x10 the club at bat
    unsigned int mPitch : 4;      //      which kind of pitch
    unsigned int mResult : 3;     //      a PitchResult
    unsigned int mInStrikeZone : 1;
    unsigned int mUnused : 23;
};

// One plate appearance.
struct cAtBat {
    void Clear()
    {
        mPitchCount = 0;
        mFirstPitch = 0;
        mBatterID = 0;
        mResult = PLAY_NONE;
    }

    int mSide;                  // 0x00 the club at bat
    int mBatterID;              // 0x04
    int mFirstPitch;            // 0x08 the index of its first pitch in the log
    unsigned char mPitchCount;  // 0x0C
    int mResult;                // 0x10 a PlayResult
};

// The plate appearances of a game, up to 100. After that it starts again from the first.
class cAtBatList {
public:
    enum { MAX_AT_BATS = 100 };

    cAtBatList();

    void Clear();
    void Unk80087D08();
    void AddPitch(int side, int batterID, int pitch);
    void StartAtBat(int side, int batterID, int firstPitch);
    int GetAtBatCount(int side, int batterID) const;
    cAtBat* GetAtBat(int side, int batterID, int number);
    void OnPitchesRemoved(unsigned int count);
    void SetResult(int result);

    unsigned int GetCount() const { return mCount; }
    const cAtBat& operator[](int index) const { return mAtBats[index]; }

    cAtBat mAtBats[MAX_AT_BATS];  // 0x000
    unsigned int mCount;          // 0x7D0
    int mBatterID;                // 0x7D4 the batter now at the plate
    int mUnk7D8;                  // 0x7D8 unknown use: 2
    int mWrapped;                 // 0x7DC the list has started again from the first

    virtual ~cAtBatList() {}

private:
    int AddAtBat();
};

// How the pitches of each kind have fared, by the club at bat and by whether they were in the strike
// zone. The pitcher's choice of a pitch reads it.
class cPitchHistory {
public:
    enum {
        NUM_SIDES = 5,
        NUM_PITCHES = 16
    };

    // What the counts of a kind of pitch are of.
    enum Count {
        COUNT_STRIKES = 0,
        COUNT_BALLS = 1,
        COUNT_BASES = 2,   // the bases the batters reached with hits off it
        COUNT_OUTS = 3,
        COUNT_OTHER = 4,
        NUM_COUNTS
    };

    struct Entry {
        void Clear()
        {
            mTotal = 0;
            for (int i = 0; i < NUM_COUNTS; ++i)
                mCounts[i] = 0;
        }

        void Add(int count)
        {
            ++mCounts[count];
            ++mTotal;
        }

        void Add(int count, int bases)
        {
            if (bases && count == COUNT_BASES)
                mCounts[count] += bases;
            else
                ++mCounts[count];
            ++mTotal;
        }

        int mTotal;
        int mCounts[NUM_COUNTS];
    };

    cPitchHistory();

    float GetScore(int side, int pitch, float* strikes, float* outs, float baseScore) const;
    void AddPitchResult(int side, int pitch, int result, COORD2 location);
    void AddPlayResult(int side, int pitch, int result, COORD2 location);

private:
    int IsOutsideZone(const COORD2& location) const;
    int GetPitchResultCount(int result) const;
    int GetPlayResultCount(int result, int* bases) const;

    unsigned char mPitchCounts[NUM_SIDES][NUM_PITCHES];  // 0x00
    Entry mEntries[NUM_SIDES][NUM_PITCHES][2];           // 0x50 the second is for outside the zone
};

// The log of a game's pitches, up to 600.
class cPitchLog {
public:
    enum {
        MAX_PITCHES = 600,
        PITCHES_REMOVED = 30
    };

    cPitchLog();

    void Clear();
    void OnStealAttempt(cPlayer* runner, cPlayer* catcher, int base, int safe);
    void Unk80088020(int unk);

    // The events of play.
    void AddPitch(int side, int pitcherID, int batterID, COORD2 location, int pitch);
    void OnPitchReleased(int side, int pitcherID, int batterID, cPitchReleasedEvent* event);
    void OnNewBatter(int batterID);
    void OnEndOfPlay();
    void OnPitchDone();
    // Both are for the last pitch.
    void SetPitchResult(int result);
    void SetPlayResult(int result);
    // The pitch being logged was wide on purpose and does not go in the history.
    void SkipPitch() { mSkipPitch = 1; }

    // Questions about the whole game.
    int GetPitchCount(int side) const;
    int GetPlayerPitchCount(int pitcherID, int side) const;
    int GetLastPlayResult() const;
    int CountHitBatters() const;
    int GetBattersHitByPitcher(int side, int pitcherID) const;
    void GetInningCounts(int* walks, int* hits, int* hitBatters);
    float GetChaseRate(int side, int* swings, int limit) const;
    int GetAtBatCount(int side, int batterID) const;
    cAtBat* GetAtBat(int side, int number, int batterID);
    void GetAveragePitchSide(int side, int* count, float* location);
    float GetPitchRepetition() const;
    float GetPitchRepetitionFactor() const;

    // One pitch: its index, or -1 for the last.
    int ResolveIndex(int index) const;
    int GetSide(int index) const;
    int GetBatterID(int index) const;
    int GetPitcherID(int index) const;
    unsigned int GetResult(int index) const;
    unsigned int GetPitch(int index) const;
    COORD2 GetLocation(int index) const;

    int GetCount() const;
    int GetLastIndex() const;

    cBackend* mBackend;     // 0x0000 the scorekeeper of the game
    unsigned int mCount;    // 0x0004
    int mLastIndex;         // 0x0008
    cPitchHistory mHistory; // 0x000C
    cPitchRecord* mPitches; // 0x0F5C
    cAtBatList mAtBats;     // 0x0F60
    int mPitchPending;      // 0x1744 the last pitch is not in the history yet
    float mPitchRepetition; // 0x1748 1.0 to 1.2, more for each recent pitch like the last one
    int mObviousPitch;      // 0x174C the same pitch comes again and again
    int mSkipPitch;         // 0x1750

private:
    int IsMirrored(int pitcherID, int side, int batterID) const;
    void FindObviousPitch();
    void UpdatePitchRepetition(int pitcherID, int batterID);
    cTPScene* GetScene() const;
};

#endif
