// ingameteam.h: a club during a game: its players, lineup, bullpen and statistics, copied from the
// database when the game is set up. The file and class names are ours.
#ifndef COMMON_DATABASE_INGAMEDATA_INGAMETEAM_H
#define COMMON_DATABASE_INGAMEDATA_INGAMETEAM_H

#include "common/database/playerposition.h"
#include "common/ai/player/attributemodifier.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasedescriptorops.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/picklist.h"
#include "common/database/playerlists.h"
#include "common/database/standings.h"

#include <stdlib.h>

enum {
    MAX_ROSTER_PLAYERS = 25,
    MAX_PITCHERS_USED = 16,
    MAX_LEAGUE_TEAMS = 34,
    MAX_LEAGUE_PLAYERS = 3250,
    NUM_LINEUP_SPOTS = 9,
    NUM_LEADERS = 10,
    SPLIT_LEFT = 0,   // against left-handers
    SPLIT_RIGHT = 1,
    NUM_STAT_SPLITS = 2,
    ALL_STAT_SPLITS = 2  // reads the two splits together
};

// The three sets of statistics a club carries.
enum StatSet {
    STATS_THIS_GAME,
    STATS_SEASON,
    STATS_LAST_SEASON,
    NUM_STAT_SETS
};

// Whether a player can still enter the game.
enum RosterStatus {
    ROSTER_AVAILABLE,
    ROSTER_INJURED,
    ROSTER_USED,
    ROSTER_EJECTED
};

// What GetLineupProblem finds wrong.
enum LineupProblem {
    LINEUP_OK,
    LINEUP_HITTER_PITCHING,
    LINEUP_PITCHER_INJURED,
    LINEUP_FIELDER_INJURED,
    LINEUP_PITCHER_EJECTED,
    LINEUP_FIELDER_EJECTED
};

// How the club rests its players before a game.
enum RestMode {
    REST_NOBODY,
    REST_TIRED_PLAYERS,
    REST_BY_DURABILITY
};

// Names among the columns of text.
enum PlayerText {
    PLAYER_FIRST_NAME = 0,
    PLAYER_LAST_NAME = 1
};

// Columns of a player's row that game code reads as a float.
enum {
    PLAYER_HEIGHT = 0, // in inches
    PLAYER_BIRTH_MONTH = 2, // from 1
    PLAYER_BIRTH_YEAR = 3,
    PLAYER_BIRTH_DAY = 4, // of the month
    PLAYER_SALARY = 5 // in dollars
};

// The injury code of a player who is not hurt but suspended.
enum {
    INJURY_SUSPENDED = 0x31
};

// The hand a player bats or throws with.
enum PlayerHand {
    HAND_RIGHT,
    HAND_LEFT,
    HAND_BOTH
};

// Batting statistics kept as one number a player.
enum BattingStat {
    BATTING_GAMES = 0,
    BATTING_STEALS = 1,
    BATTING_CAUGHT_STEALING = 2,
    BATTING_RUNS = 3,
    NUM_BATTING_STATS
};

// What is worked out from them: the share of the steals that succeed.
enum { BATTING_STEAL_PERCENTAGE = 0 };

// Batting statistics kept apart for each pitching hand: whole numbers, then averages.
enum BattingSplitStat {
    BATTING_HOME_RUNS = 0,
    BATTING_RUNS_BATTED_IN = 1,
    BATTING_SINGLES = 2,
    BATTING_DOUBLES = 3,
    BATTING_TRIPLES = 4,
    BATTING_STRIKEOUTS = 5,
    BATTING_WALKS = 6,
    BATTING_INTENTIONAL_WALKS = 7,
    BATTING_SACRIFICE_FLIES = 8,
    BATTING_SACRIFICE_BUNTS = 9,
    BATTING_HIT_BY_PITCH = 10,
    BATTING_PLATE_APPEARANCES = 11,
    NUM_BATTING_SPLIT_STATS
};

enum BattingSplitAverage {
    BATTING_HITS = 0,
    BATTING_AT_BATS = 1,
    BATTING_AVERAGE = 2,
    BATTING_ON_BASE = 3,
    BATTING_TOTAL_BASES = 4,
    BATTING_SLUGGING = 5,
    BATTING_ON_BASE_PLUS_SLUGGING = 6,
    BATTING_WALKS_DRAWN = 7
};

// Batting statistics of a career.
enum CareerBattingStat {
    CAREER_GAMES = 0,
    CAREER_AT_BATS = 1,
    CAREER_HITS = 2,
    CAREER_HOME_RUNS = 3,
    CAREER_RUNS_BATTED_IN = 4,
    CAREER_RUNS = 5,
    CAREER_STEALS = 6
};

// The one average that is kept of a batter's career, and the one of a pitcher's.
enum { CAREER_BATTING_AVERAGE = 0 };
enum { CAREER_EARNED_RUN_AVERAGE = 0 };

// Pitching statistics of a career.
enum CareerPitchingStat {
    CAREER_PITCHER_GAMES = 0,
    CAREER_EARNED_RUNS = 1,
    CAREER_LOSSES = 2,
    CAREER_WINS = 3,
    CAREER_SAVES = 4,
    CAREER_PITCHER_WALKS = 5,
    CAREER_PITCHER_STRIKEOUTS = 6,
    CAREER_INNINGS = 7,
    CAREER_OUTS = 8
};

// Pitching statistics kept as one number a pitcher: whole numbers, then averages.
enum PitchingStat {
    PITCHING_GAMES = 0,
    PITCHING_INNINGS = 1,
    PITCHING_OUTS = 2,  // outs past the last full inning
    PITCHING_WINS = 3,
    PITCHING_LOSSES = 4,
    PITCHING_RUNS = 5,
    PITCHING_EARNED_RUNS = 6,
    PITCHING_SAVES = 7,
    PITCHING_BLOWN_SAVES = 8,
    PITCHING_STARTS = 9,
    PITCHING_COMPLETE_GAMES = 10,
    PITCHING_SHUTOUTS = 11,
    PITCHING_PICKOFFS = 12,
    PITCHING_WILD_PITCHES = 13,
    NUM_PITCHING_STATS
};

enum PitchingAverage {
    PITCHING_INNINGS_PITCHED = 0,  // with the outs past the last one as thirds
    PITCHING_EARNED_RUN_AVERAGE = 1,
    PITCHING_WIN_PERCENTAGE = 2,
    PITCHING_WALKS_HITS_PER_INNING = 3,
    PITCHING_SAVE_CHANCES = 4,
    PITCHING_WALKS_PER_NINE = 5,
    PITCHING_STRIKEOUTS_PER_NINE = 6,
    PITCHING_HITS_PER_NINE = 7
};

// Pitching statistics kept apart for each batting hand: whole numbers, then averages.
enum PitchingSplitStat {
    PITCHING_WALKS = 0,
    PITCHING_INTENTIONAL_WALKS = 1,
    PITCHING_STRIKEOUTS = 2,
    PITCHING_HIT_BATTERS = 3,
    PITCHING_SINGLES = 4,
    PITCHING_DOUBLES = 5,
    PITCHING_TRIPLES = 6,
    PITCHING_HOME_RUNS = 7,
    PITCHING_SACRIFICE_FLIES = 8,
    PITCHING_SACRIFICE_BUNTS = 9,
    PITCHING_BATTERS_FACED = 10,
    NUM_PITCHING_SPLIT_STATS
};

enum PitchingSplitAverage {
    PITCHING_HITS = 0,
    PITCHING_AT_BATS = 1,
    PITCHING_TOTAL_BASES = 2,
    PITCHING_OPPONENT_AVERAGE = 3,
    PITCHING_OPPONENT_ON_BASE = 4,
    PITCHING_OPPONENT_SLUGGING = 5,
    PITCHING_OPPONENT_ON_BASE_PLUS_SLUGGING = 6
};

// Fielding statistics.
enum FieldingStat {
    FIELDING_PUT_OUTS = 0,
    FIELDING_ERRORS = 1,
    FIELDING_ASSISTS = 2,
    NUM_FIELDING_STATS
};

// What is worked out from them: the chances to make an out, and the share without an error.
enum FieldingAverage {
    FIELDING_CHANCES = 0,
    FIELDING_PERCENTAGE = 1
};

// The share value is of total, or 0 without a total.
inline float Ratio(int value, int total)
{
    return (float)total > 0.0f ? (float)value / (float)total : 0.0f;
}

// A random index below count.
inline unsigned int RandomIndex(unsigned int count)
{
    return count != 0 ? rand() % count : 0;
}

// Rounds an average to the three places a box score shows.
inline void RoundAverage(float& average)
{
    int digits = int(average * 10000.0f);
    if (digits % 10 >= 5)
        digits += 10;
    digits /= 10;
    average = digits * 0.001f;
}

// The parts of the field a stand-in can move between.
enum FieldGroup {
    FIELD_GROUP_INFIELD,
    FIELD_GROUP_OUTFIELD,
    FIELD_GROUP_OTHER
};

inline int GetFieldGroup(PlayerPosition position)
{
    switch (position) {
    case POSITION_PITCHER:
        return FIELD_GROUP_OTHER;
    case POSITION_CATCHER:
        return FIELD_GROUP_OTHER;
    case POSITION_DESIGNATED_HITTER:
        return FIELD_GROUP_OTHER;
    case POSITION_FIRST_BASE:
    case POSITION_SECOND_BASE:
    case POSITION_THIRD_BASE:
    case POSITION_SHORTSTOP:
        return FIELD_GROUP_INFIELD;
    case POSITION_LEFT_FIELD:
    case POSITION_CENTER_FIELD:
    case POSITION_RIGHT_FIELD:
        return FIELD_GROUP_OUTFIELD;
    }
    return FIELD_GROUP_OTHER;
}

// How a club is to be set up for a game.
struct cTeamSetup {
    cTeamSetup() {}
    cTeamSetup(unsigned int team, int lineupType, int restMode, int seasonPart)
        : mTeamID(team), mLineupType(lineupType), mRestMode(restMode), mSeasonPart(seasonPart) {}

    unsigned int mTeamID;  // 0x00 database key of the club
    int mLineupType;       // 0x04 which of the club's saved lineups to use (cInGameLineup::mType)
    int mRestMode;         // 0x08 a RestMode
    int mSeasonPart;       // 0x0C an eSeasonPart, for the chances that a tired player sits out
};

// One player on the club. In progress: four bytes are unknown.
struct cInGameRosterEntry {
    void ResetGameData();

    int mPlayerID;                                         // 0x00 0 for an empty place
    int mStatus;                                           // 0x04 a RosterStatus
    unsigned char mGrandSlams;                             // 0x08 in this game, as all to 0x0B
    unsigned char mInsideTheParkHomeRuns;                  // 0x09
    unsigned char mStealsOfHome;                           // 0x0A
    unsigned char mRunnersThrownOutAtHome;                 // 0x0B outs he made or threw for
    unsigned char mPositionsPlayed[NUM_LINEUP_POSITIONS];  // 0x0C half-innings at each position

    // His place among the league's top ten in each category, or -1 outside it. The season ranks are
    // filled in the dynasty and owner modes only.
    signed char mSeasonPitchingRanks[6];                   // 0x16
    signed char mPitchingRanks[6];                         // 0x1C
    signed char mSeasonBattingRanks[8];                    // 0x22
    signed char mBattingRanks[8];                          // 0x2A
};

// One set of statistics for the whole roster.
struct cInGameStatSet {
    cInGameStatSet();

    DatabaseAuxiliaryPairRowIndex mPitching;           // 0x000
    cDatabaseIndex* mPitchingSplits[NUM_STAT_SPLITS];  // 0x028 the two below, by batting hand
    DatabaseExtendedByteRowIndex mBatting;             // 0x030
    cDatabaseIndex* mBattingSplits[NUM_STAT_SPLITS];   // 0x058 the two below, by pitching hand
    DatabaseExtendedPackedRowIndex mFielding;          // 0x060
    DatabaseAuxiliaryGroupRowIndex mPitchingSplit1;    // 0x088
    DatabaseAuxiliaryGroupRowIndex mPitchingSplit0;    // 0x0B0
    DatabaseExtendedRow12Index mBattingSplit1;         // 0x0D8
    DatabaseExtendedRow12Index mBattingSplit0;         // 0x100
};

// A pitcher's outing, in the order the club's pitchers entered.
struct cInGamePitcherLine {
    void Reset()
    {
        mPlayerID = 0;
        mFirstInning = 0;
        mLastInning = 0;
        mLead = 0;
        mRunnersOnBase = 0;
    }

    int mPlayerID;                 // 0x0
    unsigned char mFirstInning;    // 0x4 inning he entered in
    unsigned char mLastInning;     // 0x5 inning he left in
    signed char mLead;             // 0x6 his club's lead when he left
    unsigned char mRunnersOnBase;  // 0x7 runners on base when he entered
};

// A player's first time at bat, in the order the club's players came up. In progress: one member is
// unknown.
struct cInGameBatterLine {
    void Reset()
    {
        mPlayerID = 0;
        mUnk4 = 0;
        mPosition = -1;
    }

    int mPlayerID;  // 0x0
    int mUnk4;      // 0x4 unknown use: 0 when he first comes up
    int mPosition;  // 0x8 the position he played then
};

// Who bats when and who plays where. In progress: one member is unknown.
struct cInGameLineup {
    cInGameLineup();
    void Reset();
    cInGameLineup& operator=(const cInGameLineup& other);

    int mType;                                       // 0x00 which of the club's saved lineups this
                                                     //      is: 0 and 2 have a designated hitter,
                                                     //      1 and 3 do not, 4 is none of them
    cPickListBase<unsigned char> mOrder;                 // 0x04 roster indexes in batting order
    unsigned char mPositions[NUM_LINEUP_POSITIONS];  // 0x18 roster index at each position
    int mUnk24;                                      // 0x24 unknown use: 1 when a practice sets up
                                                     //      a pitcher or a batting order, 2 for a
                                                     //      hitter
    unsigned char mOrderItems[NUM_LINEUP_SPOTS];     // 0x28 the batting order's entries
};

inline cInGameLineup::cInGameLineup() : mOrder(mOrderItems, NUM_LINEUP_SPOTS)
{
    Reset();
}

inline cInGameLineup& cInGameLineup::operator=(const cInGameLineup& other)
{
    mType = other.mType;
    unsigned int count = other.mOrder.GetCount();
    mOrder.Clear();
    unsigned int i;
    for (i = 0; i < count; ++i)
        mOrder.Append(other.mOrder[i]);
    for (i = 0; i < NUM_LINEUP_POSITIONS; ++i)
        mPositions[i] = other.mPositions[i];
    return *this;
}

inline void cInGameLineup::Reset()
{
    mType = 4;
    mOrder.Clear();
    for (int i = 0; i < NUM_LINEUP_POSITIONS; ++i)
        mPositions[i] = NO_ROSTER_INDEX;
    mUnk24 = 0;
}

// The two pitchers warming up.
struct cInGameBullpen {
    cInGameBullpen();
    void Reset();

    cPickListBase<unsigned char> mPitchers;  // 0x00 roster indexes
    unsigned char mItems[2];             // 0x14 the list's entries
};

inline cInGameBullpen::cInGameBullpen() : mPitchers(mItems, 2)
{
    Reset();
}

inline void cInGameBullpen::Reset()
{
    mPitchers.Clear();
    for (int i = 0; i < 2; ++i)
        mItems[i] = 0;
}

// The club's pitchers by role, as roster indexes.
struct cInGamePitchingStaff {
    cInGamePitchingStaff()
        : mStarters(mStarterItems, 5),
          mLongRelievers(mLongRelieverItems, 3),
          mMiddleRelievers(mMiddleRelieverItems, 4),
          mSetupMen(mSetupItems, 2),
          mClosers(mCloserItems, 1)
    {
    }

    cPickListBase<unsigned char> mStarters;         // 0x00 the rotation; the pick starts next
    cPickListBase<unsigned char> mLongRelievers;    // 0x14
    cPickListBase<unsigned char> mMiddleRelievers;  // 0x28
    cPickListBase<unsigned char> mSetupMen;         // 0x3C
    cPickListBase<unsigned char> mClosers;          // 0x50
    unsigned char mStarterItems[5];             // 0x64 the lists' entries, to the end
    unsigned char mLongRelieverItems[3];        // 0x69
    unsigned char mMiddleRelieverItems[4];      // 0x6C
    unsigned char mSetupItems[2];               // 0x70
    unsigned char mCloserItems[1];              // 0x72
};

// The club as it stood before the first pitch, so the game can be started over.
struct cInGameSnapshot {
    cInGameLineup mLineup;         // 0x00
    DatabaseRecordBuffer mRecord;  // 0x34
};

// Every player on the club with his statistics and ratings.
struct cInGamePlayers {
    // The players by roster index, for others to read.
    class cEntryList {
    public:
        cEntryList(const cInGameRosterEntry* entries) : mEntries(entries) {}
        const cInGameRosterEntry& GetEntry(int index) const { return mEntries[index]; }

    private:
        const cInGameRosterEntry* mEntries;
    };

    cInGamePlayers();

    cEntryList GetEntries() const { return cEntryList(mEntries); }

    cInGameRosterEntry mEntries[MAX_ROSTER_PLAYERS];     // 0x000
    cInGameStatSet mStats[NUM_STAT_SETS];                // 0x514
    DatabaseAuxiliaryMainRowIndex mPitcherRatings;       // 0x88C columns: ePitchAttrib
    DatabaseExtendedMainRowIndex mPlayerRatings;         // 0x8B4 columns: ePlayerAttrib
    cDatabaseIndex* mHandRatings[NUM_STAT_SPLITS];       // 0x8DC the two below: ratings that
                                                         //       depend on the opponent's hand
    DatabaseExtendedSideRowIndex mHandRating1;           // 0x8E4
    DatabaseExtendedSideRowIndex mHandRating0;           // 0x90C
    DatabaseAuxiliaryTailRow16Index mCareerBatting;      // 0x934
    DatabaseAuxiliaryTailRowIndex mCareerPitching;       // 0x95C
};

inline cInGamePlayers::cInGamePlayers()
    : mPitcherRatings("", 0, MAX_ROSTER_PLAYERS),
      mPlayerRatings("", 0, MAX_ROSTER_PLAYERS),
      mHandRating1("", 0, MAX_ROSTER_PLAYERS),
      mHandRating0("", 0, MAX_ROSTER_PLAYERS),
      mCareerBatting("IG Career DB", 0, MAX_ROSTER_PLAYERS),
      mCareerPitching("IG Career DB", 0, MAX_ROSTER_PLAYERS)
{
    mHandRatings[1] = &mHandRating1;
    mHandRatings[0] = &mHandRating0;
}

inline cInGameStatSet::cInGameStatSet()
    : mPitching("IG Stat DB", 0, MAX_ROSTER_PLAYERS),
      mBatting("IG Stat DB", 0, MAX_ROSTER_PLAYERS),
      mFielding("IG Stat DB", 0, MAX_ROSTER_PLAYERS),
      mPitchingSplit1("IG Stat DB", 0, MAX_ROSTER_PLAYERS),
      mPitchingSplit0("IG Stat DB", 0, MAX_ROSTER_PLAYERS),
      mBattingSplit1("IG Stat DB", 0, MAX_ROSTER_PLAYERS),
      mBattingSplit0("IG Stat DB", 0, MAX_ROSTER_PLAYERS)
{
    mPitchingSplits[1] = &mPitchingSplit1;
    mPitchingSplits[0] = &mPitchingSplit0;
    mBattingSplits[1] = &mBattingSplit1;
    mBattingSplits[0] = &mBattingSplit0;
}

// In progress: the members named mUnk are unknown.
class cInGameTeam {
public:
    cInGameTeam();

    void Reset();
    void Setup(const cTeamSetup* setup, int ratingsOnly, int keep, float boost);
    void SetupLineup(unsigned int teamID, unsigned int lineupType);
    void SetupHitter(unsigned int teamID, int playerID);
    void SetupPitcher(unsigned int teamID, int playerID, int withCatcher);
    void SaveSnapshot();
    void RestoreSnapshot();
    void ResetGameData();
    void StartGame(int mode, unsigned int gameMode);
    // Reads whether the club leads its division or is at the bottom of it.
    void LoadStandings();

    // The roster. An index is a place in mPlayers; NO_ROSTER_INDEX stands for nobody.
    unsigned char FindRosterIndex(int playerID, int useFirst);
    unsigned char GetRosterIndex(int playerID) { return FindRosterIndex(playerID, 1); }
    int GetPlayerID(unsigned char rosterIndex) { return mPlayers.mEntries[rosterIndex].mPlayerID; }
    int GetPlayerStatus(unsigned int rosterIndex);
    bool IsAvailable(unsigned char rosterIndex) { return GetPlayerStatus(rosterIndex) == 0; }
    void SetPlayerStatus(unsigned int rosterIndex, int status);
    int IsPitcher(unsigned char rosterIndex);
    int IsPlayerPitcher(int playerID);
    char* GetPlayerText(int field, unsigned char rosterIndex, char* text)
    {
        return mPlayers.mPlayerRatings.ReadText(field, rosterIndex, text);
    }
    int GetPrimaryPosition(unsigned char rosterIndex)
    {
        return mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, rosterIndex);
    }
    int GetSecondaryPosition(unsigned char rosterIndex)
    {
        return mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SECONDARY_POSITION, rosterIndex);
    }

    // A rating, as a number or as a fraction of the most it can be. A split is 0 or 1.
    int GetPitcherRating(int field, unsigned char rosterIndex)
    {
        return mPlayers.mPitcherRatings.ReadInt(field, rosterIndex);
    }
    int GetPlayerRating(int field, unsigned char rosterIndex)
    {
        return mPlayers.mPlayerRatings.ReadInt(field, rosterIndex);
    }
    float GetPitcherNormalized(int field, unsigned char rosterIndex)
    {
        return ReadNormalizedDatabaseField(&mPlayers.mPitcherRatings, field, rosterIndex);
    }
    // How good the pitcher's pitch is, all in all. The fastball is 0.
    float GetPitchScore(int pitch, unsigned char rosterIndex)
    {
        return mPlayers.mPitcherRatings.ReadFloat(pitch, rosterIndex);
    }
    float GetPlayerNormalized(int field, unsigned char rosterIndex)
    {
        return ReadNormalizedDatabaseField(&mPlayers.mPlayerRatings, field, rosterIndex);
    }
    float GetHandNormalized(int field, unsigned char rosterIndex, int split)
    {
        return ReadNormalizedDatabaseField(mPlayers.mHandRatings[split], field, rosterIndex);
    }

    // The numbers of the animations that only one player has.
    int GetBatterAnimations(unsigned int rosterIndex)
    {
        return mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_BATTINGSTANCE, rosterIndex);
    }
    int GetPitcherAnimations(unsigned int rosterIndex)
    {
        return mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_PITCHER_DELIVERY, rosterIndex);
    }

    void SetPitcherRating(int field, unsigned int rosterIndex, int value)
    {
        mPlayers.mPitcherRatings.WriteInt(field, rosterIndex, value);
    }
    void SetPlayerRating(int field, unsigned char rosterIndex, int value)
    {
        mPlayers.mPlayerRatings.WriteInt(field, rosterIndex, value);
    }

    // The batter up now. The player's id comes from the roster entry the index picks.
    int GetCurrentBatterID() { return mPlayers.mEntries[GetCurrentBatterIndex()].mPlayerID; }
    unsigned char GetCurrentBatterIndex() { return mLineup.mOrder.GetPicked(); }
    // The roster index of the player at a place of the batting order.
    unsigned char GetOrder(unsigned char spot) { return mLineup.mOrder[spot]; }

    // The hands the players use, which decide the split a statistic goes to.
    int GetBattingHand(unsigned int row)
    {
        return mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_BATS, row);
    }
    int GetThrowingHand(unsigned int row)
    {
        return mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_THROWS, row);
    }

    int GetPitchingHand() { return GetThrowingHand(mLineup.mPositions[POSITION_PITCHER]); }

    // The runs the club has scored, in one inning and over all of them. An inning is counted from 0.
    int GetInningRuns(unsigned char inning) const { return mRecord.mBytes[inning]; }
    void SetInningRuns(unsigned char inning, int runs) { mRecord.mBytes[inning] = runs; }
    int GetRuns() const
    {
        int runs = 0;
        for (int inning = 0; inning < 128; ++inning)
            runs += GetInningRuns(inning);
        return runs;
    }

    // The bases the club has stolen in this game.
    int GetSteals()
    {
        int steals = 0;
        for (unsigned char row = 0; row < mRosterCount; ++row)
            steals += GetBattingStat(BATTING_STEALS, row, STATS_THIS_GAME);
        return steals;
    }

    // The hits of the club in this game.
    int GetHits()
    {
        int hits = 0;
        for (unsigned char row = 0; row < mRosterCount; ++row)
            hits += (int)GetBattingSplitAverage(BATTING_HITS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
        return hits;
    }

    // The batters that the club's pitchers have hit in this game.
    int GetHitBatters()
    {
        int batters = 0;
        for (unsigned char row = 0; row < mRosterCount; ++row)
            batters += GetPitchingSplitStat(PITCHING_HIT_BATTERS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
        return batters;
    }

    // What a player has done in this game.
    unsigned int GetGameHits(unsigned int row)
    {
        return (unsigned int)GetBattingSplitAverage(BATTING_HITS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    }
    int GetGrandSlams(int rosterIndex) const { return mPlayers.mEntries[rosterIndex].mGrandSlams; }
    int GetStealsOfHome(int rosterIndex) const { return mPlayers.mEntries[rosterIndex].mStealsOfHome; }
    int GetRunnersThrownOutAtHome(int rosterIndex) const
    {
        return mPlayers.mEntries[rosterIndex].mRunnersThrownOutAtHome;
    }

    void AddRun(unsigned char inning)
    {
        if (mRecord.mBytes[inning] < 255)
            ++mRecord.mBytes[inning];
    }

    // Each counts one more of a statistic in this game.
    void AddBattingStat(int field, unsigned int row)
    {
        mPlayers.mStats[STATS_THIS_GAME].mBatting.WriteInt(
            field, row, mPlayers.mStats[STATS_THIS_GAME].mBatting.ReadInt(field, row) + 1);
    }
    void AddPitchingStat(int field, unsigned int row)
    {
        mPlayers.mStats[STATS_THIS_GAME].mPitching.WriteInt(
            field, row, mPlayers.mStats[STATS_THIS_GAME].mPitching.ReadInt(field, row) + 1);
    }
    void AddFieldingStat(int field, unsigned int row)
    {
        mPlayers.mStats[STATS_THIS_GAME].mFielding.WriteInt(
            field, row, mPlayers.mStats[STATS_THIS_GAME].mFielding.ReadInt(field, row) + 1);
    }
    void AddBattingSplitStat(int field, unsigned int row, int split)
    {
        int count = mPlayers.mStats[STATS_THIS_GAME].mBattingSplits[split]->ReadInt(field, row);
        mPlayers.mStats[STATS_THIS_GAME].mBattingSplits[split]->WriteInt(field, row, count + 1);
    }
    void AddPitchingSplitStat(int field, unsigned int row, int split)
    {
        int count = mPlayers.mStats[STATS_THIS_GAME].mPitchingSplits[split]->ReadInt(field, row);
        mPlayers.mStats[STATS_THIS_GAME].mPitchingSplits[split]->WriteInt(field, row, count + 1);
    }

    // The database keys of the club and of its manager.
    unsigned int GetTeamID() const { return mRecord.mKey; }
    int GetManagerID() const { return mRecord.mManagerID; }
    // A number from the manager's row.
    int GetManagerInt(int field) { return mManager.DatabaseWideRowIndex::ReadInt(field, 0); }

    // The lineup.
    void SetPitcher(int playerID);
    // Takes one of the club's saved lineups.
    void LoadLineup(int type);
    void SwapLineupSpots(unsigned int first, unsigned int second);
    int FindLineupSpot(int rosterIndex);
    unsigned char GetUpcomingBatter(int offset);
    int GetBatter(unsigned char spot);
    int GetPlayerAtPosition(PlayerPosition position);
    PlayerPosition FindPositionByRosterIndex(int rosterIndex);
    PlayerPosition FindPositionByPlayer(int playerID);
    int GetLineupProblem(int designatedHitter, int* playerID);
    int UsesDesignatedHitter();
    void AssignPosition(unsigned char rosterIndex, int position);
    // Only the lineup's entry: whoever had the position is not moved.
    void PutAtPosition(unsigned char rosterIndex, int position)
    {
        mLineup.mPositions[position] = rosterIndex;
    }
    void Substitute(unsigned char rosterIndex, int position);
    void ChangePitcher(int playerID, int runs, int opponentRuns, int inning, int runnersOnBase);

    // The pitching staff.
    // The roster indexes of the pitchers, by their job.
    int GetStarterCount() { return mStaff.mStarters.GetCount(); }
    int GetLongRelieverCount() { return mStaff.mLongRelievers.GetCount(); }
    int GetMiddleRelieverCount() { return mStaff.mMiddleRelievers.GetCount(); }
    int GetCloserCount() { return mStaff.mClosers.GetCount(); }
    int GetSetupManCount() { return mStaff.mSetupMen.GetCount(); }
    unsigned char GetStarter(unsigned char place) { return mStaff.mStarters[place]; }
    unsigned char GetLongReliever(unsigned char place) { return mStaff.mLongRelievers[place]; }
    unsigned char GetMiddleReliever(unsigned char place) { return mStaff.mMiddleRelievers[place]; }
    unsigned char GetSetupMan(unsigned char place) { return mStaff.mSetupMen[place]; }
    unsigned char GetCloser(unsigned char place) { return mStaff.mClosers[place]; }
    // Who pitched in this game, in order.
    int GetPitcherUsed(unsigned char place) const { return mPitchersUsed[place].mPlayerID; }
    int IsStarter(int playerID);
    int IsLongReliever(int playerID);
    int IsMiddleReliever(int playerID);
    int IsSetupMan(int playerID);
    int IsCloser(int playerID);
    // How the manager stands with the umpires.
    void SetUmpirePatience(float patience) { mUmpirePatience = patience; }
    void SetManagerEjected(int ejected) { mManagerEjected = ejected; }
    void SetArguedPitch(int argued) { mArguedPitch = argued; }
    void SetArguedInning(int argued) { mArguedInning = argued; }
    int HasBenchAndBullpen();
    int HasBenchPlayer();
    int HasReliever();
    int HasBullpenReliever();
    void AddBullpenPlayer(int playerID);
    void AddBullpenPitcher(unsigned char rosterIndex);
    int GetBullpenPlayer(int index);
    int GetBullpenCount() { return mBullpen.mPitchers.GetCount(); }
    float GetPitcherEnergy();

    // Statistics. A field is one of the enumerators above, a row is a roster index, a set is a
    // StatSet, and a split is 0, 1 or ALL_STAT_SPLITS. The season forms add this game to the season
    // and the career forms add it to the career.
    void SetBattingStat(int field, unsigned int row, int value, int set);
    void SetPitchingStat(int field, unsigned int row, int value, int set);
    void SetPitchingSplitStat(int field, unsigned int row, int split, int value, int set);
    void AddPitchingStat(int field, unsigned char row, int amount, int set)
    {
        cInGameStatSet& stats = mPlayers.mStats[set];
        stats.mPitching.WriteInt(field, row, stats.mPitching.ReadInt(field, row) + amount);
    }
    void AddPitchingSplitStat(int field, unsigned char row, int split, int amount, int set)
    {
        cInGameStatSet& stats = mPlayers.mStats[set];
        int value = stats.mPitchingSplits[split]->ReadInt(field, row);
        stats.mPitchingSplits[split]->WriteInt(field, row, value + amount);
    }
    void AddPitcherOut(unsigned int row);
    int GetBattingStat(int field, unsigned int row, int set);
    int GetPitchingStat(int field, unsigned int row, int set);
    float GetPitchingAverage(int field, unsigned int row, int set);
    int GetFieldingStat(int field, unsigned int row, int set);
    int GetPitchingSplitStat(int field, unsigned int row, int split, int set);
    float GetPitchingSplitAverage(int field, unsigned int row, int split, int set);
    int GetBattingSplitStat(int field, unsigned int row, int split, int set);
    float GetBattingSplitAverage(int field, unsigned int row, int split, int set);
    int GetSeasonBattingStat(int field, unsigned int row);
    int GetSeasonPitchingStat(int field, unsigned int row);
    float GetSeasonPitchingAverage(int field, unsigned int row);
    int GetSeasonFieldingStat(int field, unsigned int row);
    int GetSeasonPitchingSplitStat(int field, unsigned int row, int split);
    float GetSeasonPitchingSplitAverage(int field, unsigned int row, int split);
    int GetSeasonBattingSplitStat(int field, unsigned int row, int split);
    float GetSeasonBattingSplitAverage(int field, unsigned int row, int split);
    int GetCareerBattingStat(int field, unsigned int row);
    float GetCareerBattingAverage(int field, unsigned int row);
    int GetCareerPitchingStat(int field, unsigned int row);
    float GetCareerPitchingAverage(int field, unsigned int row);
    int GetHandRating(int field, unsigned int row, int split);

    // The name of the club.
    void GetName(char* text) { mTeamInfo.ReadText(TEAMTEXT_NAME, 0, text); }
    void GetCity(char* text) { mTeamInfo.ReadText(TEAMTEXT_CITY, 0, text); }
    // The three letters that stand for the club.
    void GetAbbreviation(char* text) { mTeamInfo.ReadText(TEAMTEXT_ABBREVIATION, 0, text); }

    void AddBatterUsed(int playerID, int position, int unk4)
    {
        mBattersUsed[mBattersUsedCount].mPlayerID = playerID;
        mBattersUsed[mBattersUsedCount].mPosition = position;
        mBattersUsed[mBattersUsedCount].mUnk4 = unk4;
        ++mBattersUsedCount;
    }

    // Whether a pitcher has thrown a no-hitter so far, and whether nobody has reached base either.
    int HasNoHitter(int rosterIndex);
    int HasPerfectGame(int rosterIndex);

    // The errors of the club in this game.
    int GetErrors()
    {
        int errors = 0;
        for (unsigned char row = 0; row < mRosterCount; ++row)
            errors += GetFieldingStat(FIELDING_ERRORS, row, STATS_THIS_GAME);
        return errors;
    }

    // A player's place among the leaders in a batting category, of the season (1) or of the other set (0).
    int GetBattingRank(unsigned char rosterIndex, int field, int level) const;

    // An argument of the manager moves some of the team's ratings by this much.
    void SetMoodBoost(int boost);
    void AddMoodBoost(int amount);

    // One step of Setup, which the lineup screens also use after a change of the pitchers' roles.
    void LoadPitchingStaff();

private:
    void AddToLineup(int playerID);
    int HasAvailablePitcher(const cPickListBase<unsigned char>& pitchers);

    // The other steps of Setup.
    void LoadRoster();
    void LoadPlayers(int ratingsOnly);
    void RestPlayers(int mode, int seasonPart);
    void RestTiredPlayers(int seasonPart);
    void GetRestChances(int* chances, int seasonPart);
    PlayerPosition FindHighestChance(const int* chances);
    void RestPlayer(PlayerPosition position, int* chances, cPickListBase<unsigned char>& rested);
    void RestPlayersByDurability(int seasonPart);
    void RestTiredStarter();
    int FindReplacement(PlayerPosition position, cPickListBase<unsigned char>& rested,
                        int allowAny);
    void GetDepthChart(PlayerPosition position, cPickListBase<unsigned char>& players);
    void StartReliever();
    void ApplyRatingBoost(float boost);
    void ApplyOutOfPositionPenalties();

    // The players' places among the league's leaders.
    void LoadLeagueRanks();
    void LoadLevelRanks(int level, const int* teams, int teamCount);
    void GetLeaders(cPickListBase<int>& list, int* leaders, int count);
    void SetBattingRank(int count, const int* leaders, unsigned char rosterIndex, int field,
                        int level);
    void SetPitchingRank(int count, const int* leaders, unsigned char rosterIndex, int field,
                         int level);

public:
    cInGamePitchingStaff mStaff;                          // 0x000
    cInGameBullpen mBullpen;                              // 0x074
    DatabaseLookupMainRowIndex mTeamInfo;                 // 0x08C the club's own row
    DatabaseLookupByteRowIndex mTeamRecord;               // 0x0B4 the club's wins and losses
    DatabaseWideRowIndex mManager;                        // 0x0DC the manager's row
    float mUmpirePatience;                                // 0x104 how much more arguing the umpire takes
                                                          //       from the manager, 1 for a new game
    int mManagerEjected;                                  // 0x108
    int mArguedPitch;                                     // 0x10C the manager has argued since the last
                                                          //       pitch
    int mArguedInning;                                    // 0x110 and in this half inning, after which
                                                          //       one without a controller does not
    int mMoodBoost;                                       // 0x114 how far an argument of the manager moves
                                                          //       the team's ratings
    cTeamAttributeModifier mAttributeModifier;            // 0x118 changes to ratings in this game
    cInGameLineup mLineup;                                // 0x164
    DatabaseRecordBuffer mRecord;                         // 0x198 the club's key and line score
    unsigned char mInjuriesLeft;                          // 0x234 players the game may still injure
    unsigned char mPitchersUsedCount;                     // 0x235
    unsigned char mBattersUsedCount;                      // 0x236
    cInGamePitcherLine mPitchersUsed[MAX_PITCHERS_USED];  // 0x238
    cInGameBatterLine mBattersUsed[MAX_ROSTER_PLAYERS];   // 0x2B8
    unsigned char mRosterCount;                           // 0x3E4
    cInGamePlayers mPlayers;                              // 0x3E8
    int mPracticeHitterID;                                // 0xD6C the hitter of a home run showdown
    int mGameStakes;                                      // 0xD70 what a win is worth to the club: 1 a game
                                                          //       of the season, 2 of a playoff series, 4 of
                                                          //       the last one, and 1 more when it settles
                                                          //       the series
    int mStreak;                                          // 0xD74 games won in a row, or lost when below 0
    cInGameSnapshot mSnapshot;                            // 0xD78
    unsigned char mSavedStamina[MAX_ROSTER_PLAYERS];      // 0xE48 part of the snapshot
};

// A random number from zero up to one.
float GetRandomFraction();

// The chance in percent that a player sits out, by his freshness in tens. Only the first column is
// read.
extern int gRestChances[10][5];

// Limits a ranking to the players it accepts; without one every player counts.
typedef int (*PlayerFilter)(int playerID, int level);

// Each sorts the leading players of the teams into list by one statistic; descending puts the
// highest first and leaders is how many of them are wanted. values is work space with room for
// every player.
inline void SortByBattingSplit(cDatabaseTableManager* database, cPickList<int>& list, float* values,
                               const int* teams, int teamCount, int field, int level,
                               PlayerFilter filter, int descending, int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetBattingSplitStat(field, playerID, level, ALL_STAT_SPLITS);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

inline void SortByBattingAverage(cDatabaseTableManager* database, cPickList<int>& list,
                                 float* values, const int* teams, int teamCount, int field,
                                 int level, PlayerFilter filter, int descending,
                                 int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetBattingAverage(field, playerID, level, ALL_STAT_SPLITS);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

inline void SortByBattingTotal(cDatabaseTableManager* database, cPickList<int>& list, float* values,
                               const int* teams, int teamCount, int field, int level,
                               PlayerFilter filter, int descending, int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetBattingStat(field, playerID, level);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

inline void SortByPitchingTotal(cDatabaseTableManager* database, cPickList<int>& list,
                                float* values, const int* teams, int teamCount, int field,
                                int level, PlayerFilter filter, int descending,
                                int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetPitchingStat(field, playerID, level);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

inline void SortByPitchingSplit(cDatabaseTableManager* database, cPickList<int>& list,
                                float* values, const int* teams, int teamCount, int field,
                                int level, PlayerFilter filter, int descending,
                                int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetPitchingSplitStat(field, playerID, level, ALL_STAT_SPLITS);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

inline void SortByPitchingAverage(cDatabaseTableManager* database, cPickList<int>& list,
                                  float* values, const int* teams, int teamCount, int field,
                                  int level, PlayerFilter filter, int descending,
                                  int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetPitchingAverage(field, playerID, level);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

inline void SortByPitchingSplitAverage(cDatabaseTableManager* database, cPickList<int>& list,
                                       float* values, const int* teams, int teamCount, int field,
                                       int level, PlayerFilter filter, int descending,
                                       int leaders = NUM_LEADERS)
{
    list.Clear();
    int count = 0;
    for (int team = 0; team < teamCount; ++team) {
        int players = database->CountTeamPlayers(teams[team]);
        for (int i = 0; i < players; ++i) {
            int playerID = database->GetTeamPlayer(teams[team], i);
            if (!filter || filter(playerID, level)) {
                list.Append(playerID);
                values[count++] = database->GetPitchingSplitAverage(field, playerID, level,
                                                                    ALL_STAT_SPLITS);
            }
        }
    }
    SortByValue(&list, values, descending, leaders);
}

#endif
