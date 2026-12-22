// ingamestate.h: a game in progress as the statistics see it: both clubs, the situation (inning,
// outs, count and bases), the favorite, and the league's all-time records. The file and class names
// are ours.
#ifndef COMMON_DATABASE_INGAMEDATA_INGAMESTATE_H
#define COMMON_DATABASE_INGAMEDATA_INGAMESTATE_H

#include "common/database/ingamedata/ingameteam.h"

// The two clubs of a game. The away team bats in the top of an inning.
enum TeamSide {
    TEAM_HOME,
    TEAM_AWAY,
    NUM_TEAM_SIDES
};

// The club a side plays against. Sides above the two clubs come in a pair of their own.
inline int GetOpponent(int side)
{
    if (side > NUM_TEAM_SIDES)
        return side == 3 ? 4 : 3;
    return side == 0;
}

inline TeamSide operator++(TeamSide& side)
{
    side = side < NUM_TEAM_SIDES ? TeamSide(side + 1) : side;
    return side;
}

// The bases, in the order they are run. Home stands for the batter.
enum FieldBase {
    BASE_FIRST,
    BASE_SECOND,
    BASE_THIRD,
    BASE_HOME,
    NUM_BASES
};

inline FieldBase operator++(FieldBase& base)
{
    base = base < NUM_BASES ? FieldBase(base + 1) : base;
    return base;
}

// The rows of the batting records.
enum BattingRecord {
    RECORD_CAREER_HITS,
    RECORD_CAREER_RUNS,
    RECORD_CAREER_STEALS,
    RECORD_CAREER_HOME_RUNS,
    RECORD_CAREER_RUNS_BATTED_IN,
    RECORD_CAREER_HITS_MILESTONE,
    RECORD_CAREER_HOME_RUNS_MILESTONE,
    RECORD_SEASON_HITS,
    RECORD_SEASON_RUNS,
    RECORD_SEASON_STEALS,
    RECORD_SEASON_HOME_RUNS,
    RECORD_SEASON_RUNS_BATTED_IN,
    RECORD_SEASON_DOUBLES,
    RECORD_SEASON_TRIPLES,
    RECORD_SEASON_WALKS,
    RECORD_SEASON_STRIKEOUTS
};

// The rows of the pitching records. Row 1 is left empty.
enum PitchingRecord {
    RECORD_CAREER_PITCHER_STRIKEOUTS = 0,
    RECORD_CAREER_SAVES = 2,
    RECORD_CAREER_PITCHER_WALKS,
    RECORD_CAREER_WINS,
    RECORD_SEASON_PITCHER_STRIKEOUTS,
    RECORD_SEASON_PITCHER_GAMES,
    RECORD_SEASON_SAVES,
    RECORD_SEASON_PITCHER_WALKS,
    RECORD_SEASON_STARTS,
    RECORD_SEASON_COMPLETE_GAMES,
    RECORD_SEASON_SHUTOUTS,
    RECORD_SEASON_WINS
};

// The columns of a record: the holder's names, and its numbers.
enum RecordText {
    RECORD_FIRST_NAME,
    RECORD_LAST_NAME
};

enum RecordNumber {
    RECORD_VALUE,
    RECORD_UNK1  // unknown use: 1 for every record in the game
};

// The share of its games a club has won, or 0 before its first.
inline float WinningPercentage(int wins, int games)
{
    return games > 0 ? float(wins) / float(games) : 0.0f;
}

// Who is on a base. In progress: one member is unknown.
struct cInGameBaseRunner {
    void Clear();
    void Set(int rosterIndex, int pitcherIndex, int earned);

    unsigned char mRosterIndex;   // 0x0 the runner on the batting club, or NO_ROSTER_INDEX
    unsigned char mPitcherIndex;  // 0x1 the pitcher who let him on, who is charged if he scores
    int mEarned;                  // 0x4 1 if his run would be earned
    int mUnk8;                    // 0x8 unknown use: always 0
};

// The situation of a game.
struct cInGameSituation {

    void ResetCount()
    {
        mBalls = 0;
        mStrikes = 0;
        mFouls = 0;
        mTwoStrikeFouls = 0;
    }

    void Reset()
    {
        mInning = 0;
        mBattingSide = TEAM_AWAY;
        mOuts = 0;
        ResetCount();
        for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
            mBases[base].Clear();
    }

    // The team at bat and the one in the field: 0 or 1.
    int GetBattingSide() const
    {
        if (mBattingSide)
            return 1;
        return 0;
    }
    int GetFieldingSide() const { return mBattingSide == 0; }
    int GetOuts() const { return mOuts; }

    unsigned char mInning;                // 0x00 counted from 0
    unsigned char mOuts;                  // 0x01 in this half-inning
    unsigned char mStrikes;               // 0x02 in this plate appearance, as the next three
    unsigned char mBalls;                 // 0x03
    unsigned char mFouls;                 // 0x04
    unsigned char mTwoStrikeFouls;        // 0x05 fouls hit with two strikes
    int mBattingSide;                     // 0x08 the TeamSide at bat
    cInGameBaseRunner mBases[NUM_BASES];  // 0x0C
};

// In progress: one member is unknown.
class cInGameState {
public:
    void Reset();
    void RestoreSnapshot();
    void SaveSnapshot();

    void SetTeams(unsigned int homeTeamID, unsigned int awayTeamID);
    void Setup(const cTeamSetup* home, const cTeamSetup* away, int ratingsOnly, int keep,
               float boost);

    // The practices, which put a few players on each club.
    void SetupMatchup(unsigned int teamID, int hitterID, int pitcherID);
    void SetupMatchup(unsigned int hitterTeamID, unsigned int pitcherTeamID, int hitterID,
                      int pitcherID);
    void SetupHitter(unsigned int teamID, int playerID);
    void SetupLineup(unsigned int teamID, unsigned int lineupType);
    void Unk80081088(unsigned int hitterTeamID, unsigned int pitcherTeamID, int hitterID,
                     int pitcherID);

    void Substitute(TeamSide side, PlayerPosition position, unsigned char rosterIndex);

    void SetBaseRunner(FieldBase base, int rosterIndex, int pitcherIndex, int earned);
    void ClearBaseRunner(FieldBase base);
    cInGameBaseRunner* GetBaseRunner(FieldBase base);
    const cInGameBaseRunner* GetBaseRunner(FieldBase base) const;
    void MoveBaseRunner(FieldBase from, FieldBase to);
    void ResetCount();
    void ResetSituation();

    int CountBaseRunners()
    {
        int runners = 0;
        for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
            if (GetBaseRunner(base)->mRosterIndex != NO_ROSTER_INDEX)
                ++runners;
        }
        return runners;
    }
    cInGameTeam* GetTeam(int side) { return &mTeams[side]; }

    int GetInning() const { return mState.mInning; }
    int GetOuts() const { return mState.mOuts; }
    int GetStrikes() const { return mState.mStrikes; }

    // The side at bat, as an index into the teams.
    bool GetBattingSide() const
    {
        bool side = false;
        if (mState.mBattingSide)
            side = true;
        return side;
    }

private:
    void LoadRecordHolders();
    void ChooseFavorite();

public:
    cInGameTeam mTeams[NUM_TEAM_SIDES];   // 0x0000
    cInGameSituation mState;              // 0x1CC8
    cInGameSituation mSavedState;         // 0x1D04 the situation before the first pitch
    int mFavorite;                        // 0x1D40 a TeamSide, or NUM_TEAM_SIDES for neither
    float mFavoriteOdds;                  // 0x1D44 1.0 without a favorite
    float mRatingBoost[NUM_TEAM_SIDES];   // 0x1D48 what the ratings were raised by, one club's gain
                                          //        being the other's loss
    int mUnk1D50;                         // 0x1D50 unknown use: cleared by Reset
    DatabaseRow28Index mBattingRecords;   // 0x1D54 rows: BattingRecord
    DatabaseRow28Index mPitchingRecords;  // 0x1D7C rows: PitchingRecord
};

// The odds of winning for a club with this record against one with this winning percentage.
extern "C" float fn_8057BC94(int games, int wins, float percentage);

#endif
