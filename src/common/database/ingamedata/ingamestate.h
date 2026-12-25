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

// What can stand for a club in place of a TeamSide.
enum eTeamRole {
    TEAM_AT_BAT = 3,
    TEAM_IN_FIELD = 4
};

// The club a side plays against, or the other role.
inline int GetOpponent(int side)
{
    if (side > NUM_TEAM_SIDES)
        return side == TEAM_AT_BAT ? TEAM_IN_FIELD : TEAM_AT_BAT;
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

// The base before. A walk back ends one before first.
inline FieldBase operator--(FieldBase& base)
{
    base = base > -1 ? FieldBase(base - 1) : base;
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
    RECORD_SEASON_STRIKEOUTS,
    NUM_BATTING_RECORDS
};

// The rows of the pitching records. Career games have no holder at the start.
enum PitchingRecord {
    RECORD_CAREER_PITCHER_STRIKEOUTS,
    RECORD_CAREER_PITCHER_GAMES,
    RECORD_CAREER_SAVES,
    RECORD_CAREER_PITCHER_WALKS,
    RECORD_CAREER_WINS,
    RECORD_SEASON_PITCHER_STRIKEOUTS,
    RECORD_SEASON_PITCHER_GAMES,
    RECORD_SEASON_SAVES,
    RECORD_SEASON_PITCHER_WALKS,
    RECORD_SEASON_STARTS,
    RECORD_SEASON_COMPLETE_GAMES,
    RECORD_SEASON_SHUTOUTS,
    RECORD_SEASON_WINS,
    NUM_PITCHING_RECORDS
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

// Who is on a base.
struct cInGameBaseRunner {
    cInGameBaseRunner() { Clear(); }

    void Clear();
    void Set(int rosterIndex, int pitcherIndex, int earned);

    unsigned char mRosterIndex;   // 0x0 the runner on the batting club, or NO_ROSTER_INDEX
    unsigned char mPitcherIndex;  // 0x1 the pitcher who let him on, who is charged if he scores
    int mEarned;                  // 0x4 1 if his run would be earned
    int mHasConsideredSteal;      // 0x8 the simulator has asked once whether he steals
};

// The situation of a game.
struct cInGameSituation {
    cInGameSituation();

    void ResetCount()
    {
        mBalls = 0;
        mStrikes = 0;
        mFouls = 0;
        mTwoStrikeFouls = 0;
    }

    void Reset();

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
    cInGameState();

    void Reset();
    void RestoreSnapshot();
    void SaveSnapshot();

    void SetTeams(unsigned int homeTeamID, unsigned int awayTeamID);
    void Setup(const cTeamSetup* home, const cTeamSetup* away, int ratingsOnly, int keep,
               float boost);

    // The practices, which put a few players on each club.
    void SetupMatchup(unsigned int teamID, int pitcherID, int hitterID);
    void SetupMatchup(unsigned int pitcherTeamID, unsigned int hitterTeamID, int pitcherID,
                      int hitterID);
    void SetupPitcher(unsigned int teamID, int playerID);
    void SetupLineup(unsigned int teamID, unsigned int lineupType);
    void Unk80081088(unsigned int pitcherTeamID, unsigned int hitterTeamID, int pitcherID,
                     int hitterID);

    void Substitute(TeamSide side, PlayerPosition position, unsigned char rosterIndex);

    void SetBaseRunner(FieldBase base, int rosterIndex, int pitcherIndex, int earned);
    void ClearBaseRunner(FieldBase base);
    cInGameBaseRunner* GetBaseRunner(FieldBase base);
    const cInGameBaseRunner* GetBaseRunner(FieldBase base) const;
    int GetRunnerIndex(FieldBase base) const { return GetBaseRunner(base)->mRosterIndex; }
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
    unsigned int GetHomeTeamID() const { return mTeams[TEAM_HOME].mRecord.mKey; }
    unsigned int GetAwayTeamID() const { return mTeams[TEAM_AWAY].mRecord.mKey; }

    int GetInning() const { return mState.mInning; }
    int GetOuts() const { return mState.mOuts; }
    int GetBalls() const { return mState.mBalls; }
    int GetStrikes() const { return mState.mStrikes; }
    void AddFoul()
    {
        int fouls = mState.mFouls;
        if (fouls < 255)
            mState.mFouls = fouls + 1;
    }
    void AddTwoStrikeFoul()
    {
        int fouls = mState.mTwoStrikeFouls;
        if (fouls < 255)
            mState.mTwoStrikeFouls = fouls + 1;
    }

    // The side at bat, as an index into the teams.
    bool GetBattingSide() const
    {
        bool side = false;
        if (mState.mBattingSide)
            side = true;
        return side;
    }

    bool GetFieldingSide() const
    {
        return !mState.mBattingSide;
    }

    void ChooseFavorite();

private:
    void LoadRecordHolders();

public:
    cInGameTeam mTeams[NUM_TEAM_SIDES];   // 0x0000
    cInGameSituation mState;              // 0x1CC8
    cInGameSituation mSavedState;         // 0x1D04 the situation before the first pitch
    int mFavorite;                        // 0x1D40 a TeamSide, or NUM_TEAM_SIDES for neither
    float mFavoriteOdds;                  // 0x1D44 1.0 without a favorite
    float mRatingBoost[NUM_TEAM_SIDES];   // 0x1D48 what the ratings were raised by, one club's gain
                                          //        being the other's loss
    int mNextVisitor;                     // 0x1D50 number of the club that comes to this park next
    DatabaseRow28Index mBattingRecords;   // 0x1D54 rows: BattingRecord
    DatabaseRow28Index mPitchingRecords;  // 0x1D7C rows: PitchingRecord
};

inline cInGameState::cInGameState()
    : mBattingRecords("", 0, NUM_BATTING_RECORDS), mPitchingRecords("", 0, NUM_PITCHING_RECORDS)
{
    Reset();
}

inline cInGameSituation::cInGameSituation()
{
    Reset();
}

inline void cInGameSituation::Reset()
{
    mInning = 0;
    mBattingSide = TEAM_AWAY;
    mOuts = 0;
    ResetCount();
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
        mBases[base].Clear();
}

// How a club's record compares with what is expected at a winning percentage.
float GetRecordOdds(int games, int wins, float percentage);

#endif
