// databasequeries.cpp: what the game asks its database about players, teams and organizations:
// statistics, stadiums, ratings, lineups, contracts and money. The path and the names are ours
// (evidence.tsv).
#include "common/database/databasetablemanager.h"

#include "common/database/awards.h"
#include "common/database/databaseindex.h"
#include "common/database/databaselocale.h"
#include "common/database/databaserows.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databasetuningstorage.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/staff.h"
#include "common/frontend/fesettings.h"
#include "common/ai/general/stadium.h"
#include "common/assetmanager/assetmanager.h"
#include "unk/calendar.h"

#include <stdio.h>

// The first year a season can be in.
enum { FIRST_YEAR = 2005 };

// The most players an organization's four teams have, with room to spare, and what a team needs to
// be able to lose one.
enum { MAX_ORGANIZATION_PLAYERS = 120, MIN_HEALTHY_PITCHERS = 7, MIN_HEALTHY_HITTERS = 10 };

// The other work of the game gets a turn once in so many rows of a long table.
enum { ROWS_PER_TURN = 32 };

// The best starters of a rotation, who count the most.
enum { NUM_TOP_STARTERS = 3 };

enum { MAX_JERSEY_NUMBER = 99 };

// What a tired player loses of a rating, by tens of freshness.
enum { NUM_TIREDNESS_STEPS = 6, FIRST_TIRED_FRESHNESS = 60 };
extern const int gBattingTiredness[NUM_TIREDNESS_STEPS];
extern const int gFieldingTiredness[NUM_TIREDNESS_STEPS];

// Puts another number in the place of what every organization pays.
extern int gUsesForcedPayroll;
extern float gForcedPayroll;

// The players that a profile can unlock, by the text IDs of their names.
enum { NUM_UNLOCKABLE_PLAYERS = 63, UNLOCKED_PLAYER_AGE = 30 };
extern const int gUnlockablePlayerFirstNames[NUM_UNLOCKABLE_PLAYERS];
extern const int gUnlockablePlayerLastNames[NUM_UNLOCKABLE_PLAYERS];

// The days in a number of years, with the leap years evened out.
inline int YearsToDays(unsigned int years) { return int(years * 365.25f); }

// The ballparks: 30 of the major league clubs, 16 that are nobody's home, nine for the minor
// league clubs and the one that an owner builds.
enum {
    FIRST_NEUTRAL_BALLPARK = 30,
    FIRST_MINOR_LEAGUE_BALLPARK = 46,
    MINIGAME_BALLPARK = 52,
    NUM_BALLPARKS = PARK_OWNER + 1,
    MINOR_LEAGUE_TEAM = 41,
    NUM_ALL_STAR_BALLPARKS = 32
};
enum { TIME_DAY, TIME_EVENING, TIME_NIGHT };
extern const int gAllStarBallparks[NUM_ALL_STAR_BALLPARKS];
extern const int gTeamBallparks[NUM_TEAMS];
extern const int gTeamSecondBallparks[NUM_TEAMS];
extern const int gDayStadiums[NUM_BALLPARKS];
extern const int gEveningStadiums[NUM_BALLPARKS];
extern const int gNightStadiums[NUM_BALLPARKS];

// Which rated positions are good enough for each position in the field and for the designated
// hitter, a bit for each.
extern const int gPositionMasks[NUM_LINEUP_POSITIONS];

// What the user's players do in spring training, as the list of results has it.
enum { MINIGAME_BATTING = 7, MINIGAME_PITCHING = 8, MINIGAME_NONE = 13 };

// The file that the schedules are read from (common/assetmanager/assetmanager_all.cpp).
void LoadScheduleBuffer();
void ReleaseScheduleBuffer();

extern "C" {
// Store a value in a column of the value bank, and read it back.
void fn_8052A404(DatabaseQuantizedValues* column, unsigned int entry, float value);
float fn_8052A894(const DatabaseQuantizedValues* column, unsigned int entry);
// Read the schedule of the major leagues, AAA, AA and A from the buffer.
void fn_8052BAA8(DatabasePairedRowArray* schedule, int unk);
void fn_8052BAFC(DatabasePairedRowArray* schedule, int unk);
void fn_8052BB50(DatabasePairedRowArray* schedule, int unk);
void fn_8052BBA4(DatabasePairedRowArray* schedule, int unk);
// Writes the score of a game on the schedule.
void fn_8052BF14(DatabasePairedRowArray* schedule, int game, cBackend* backend);
}

// A batting statistic of a player. A minor league one is added up from the tree of careers.
int cDatabaseTableManager::GetBattingStat(int stat, unsigned int playerID, int set) const
{
    if (set <= STATS_THIS_YEAR) {
        cDatabaseIndex* index = mAuxiliaryTable.mGroups[set].mIndex;
        return index->ReadInt(stat, index->FindIndexOrDefault(playerID));
    }
    DatabaseTreeAttachmentPayload year;
    mNodeTreeOwner->SumAttachmentKind1(playerID, GetYear(), GetStatSetLevel(set), year);
    switch (stat) {
    case BATTING_GAMES:
        return year.mBatting.mGames;
    case BATTING_STEALS:
        return year.mBatting.mSteals;
    case BATTING_CAUGHT_STEALING:
        return year.mBatting.mCaughtStealing;
    case BATTING_RUNS:
        return year.mBatting.mRuns;
    }
    return 0;
}

// The same for the player in a row.
int cDatabaseTableManager::GetBattingStatByRow(int stat, unsigned int row, int set) const
{
    int value;
    if (set > STATS_THIS_YEAR)
        value = GetBattingStat(stat, FindAuxiliaryKeyBySecondValue(row), set);
    else
        value = mAuxiliaryTable.mGroups[set].mIndex->ReadInt(stat, row);
    return value;
}

// A batting statistic of a player against one hand, or against both. The minor league ones are not
// kept apart by hand, and some of them are not kept at all.
int cDatabaseTableManager::GetBattingSplitStat(int stat, unsigned int playerID, int set, int split) const
{
    if (set <= STATS_THIS_YEAR) {
        if (split < ALL_STAT_SPLITS)
            return ReadBattingSplit(stat, playerID, set, split);
        return ReadBattingSplit(stat, playerID, set, SPLIT_LEFT)
            + ReadBattingSplit(stat, playerID, set, SPLIT_RIGHT);
    }
    if (HasCareerSplit(split) == 1) {
        DatabaseTreeAttachmentPayload year;
        mNodeTreeOwner->SumAttachmentKind1(playerID, GetYear(), GetStatSetLevel(set), year);
        switch (stat) {
        case BATTING_HOME_RUNS:
            return year.mBatting.mHomeRuns;
        case BATTING_RUNS_BATTED_IN:
            return year.mBatting.mRunsBattedIn;
        case BATTING_SINGLES:
            return year.mBatting.mHits - year.mBatting.mHomeRuns;
        case BATTING_DOUBLES:
        case BATTING_TRIPLES:
            return 0;
        case BATTING_STRIKEOUTS:
            return year.mBatting.mStrikeouts;
        case BATTING_WALKS:
            return year.mBatting.mWalks;
        case BATTING_INTENTIONAL_WALKS:
            return 0;
        case BATTING_SACRIFICE_FLIES:
            return year.mBatting.mSacrificeFlies;
        case BATTING_SACRIFICE_BUNTS:
            return 0;
        case BATTING_HIT_BY_PITCH:
            return 0;
        case BATTING_PLATE_APPEARANCES:
            return year.mBatting.mAtBats + year.mBatting.mWalks + year.mBatting.mSacrificeFlies;
        }
    }
    return 0;
}

// A batting average of a player against one hand, or against both.
float cDatabaseTableManager::GetBattingAverage(int average, unsigned int playerID, int set, int split) const
{
    float value = 0.0f;
    if (set <= STATS_THIS_YEAR) {
        if (split < ALL_STAT_SPLITS) {
            value = ReadBattingSplitAverage(average, playerID, set, split);
        } else {
            switch (average) {
            case BATTING_AVERAGE: {
                float hits = GetBattingAverage(BATTING_HITS, playerID, set, split);
                float atBats = GetBattingAverage(BATTING_AT_BATS, playerID, set, split);
                value = 0.0f;
                if (atBats > 0.0f)
                    value = hits / atBats;
                break;
            }
            case BATTING_ON_BASE: {
                float hits = GetBattingAverage(BATTING_HITS, playerID, set, split);
                float walks = GetBattingSplitStat(BATTING_WALKS, playerID, set, split);
                float hitByPitches = GetBattingSplitStat(BATTING_HIT_BY_PITCH, playerID, set, split);
                float atBats = GetBattingAverage(BATTING_AT_BATS, playerID, set, split);
                float sacrificeFlies = GetBattingSplitStat(BATTING_SACRIFICE_FLIES, playerID, set, split);
                float appearances = atBats + walks + hitByPitches + sacrificeFlies;
                value = 0.0f;
                if (appearances > 0.0f) {
                    value = (hits + walks + hitByPitches) / appearances;
                    RoundAverage(value);
                }
                break;
            }
            case BATTING_SLUGGING: {
                float totalBases = GetBattingAverage(BATTING_TOTAL_BASES, playerID, set, split);
                float atBats = GetBattingAverage(BATTING_AT_BATS, playerID, set, split);
                if (atBats > 0.0f) {
                    value = totalBases / atBats;
                    RoundAverage(value);
                }
                break;
            }
            case BATTING_ON_BASE_PLUS_SLUGGING: {
                float onBase = GetBattingAverage(BATTING_ON_BASE, playerID, set, split);
                float slugging = GetBattingAverage(BATTING_SLUGGING, playerID, set, split);
                value = onBase + slugging;
                break;
            }
            default:
                value = ReadBattingSplitAverage(average, playerID, set, SPLIT_LEFT)
                    + ReadBattingSplitAverage(average, playerID, set, SPLIT_RIGHT);
                break;
            }
        }
    } else if (HasCareerSplit(split) == 1) {
        DatabaseTreeAttachmentPayload year;
        mNodeTreeOwner->SumAttachmentKind1(playerID, GetYear(), GetStatSetLevel(set), year);
        switch (average) {
        case BATTING_HITS:
            value = year.mBatting.mHits;
            break;
        case BATTING_AT_BATS:
            value = year.mBatting.mAtBats;
            break;
        case BATTING_AVERAGE:
            value = year.mBatting.GetAverage();
            break;
        case BATTING_ON_BASE:
            value = year.mBatting.GetOnBase();
            break;
        case BATTING_TOTAL_BASES:
            value = year.mBatting.mTotalBases;
            break;
        case BATTING_SLUGGING:
            value = year.mBatting.GetSlugging();
            break;
        case BATTING_ON_BASE_PLUS_SLUGGING:
            // Both averages have half a thousandth added to round them. One is taken off again.
            value = year.mBatting.GetOnBase() + year.mBatting.GetSlugging() - 0.0005f;
            break;
        case BATTING_WALKS_DRAWN:
            value = year.mBatting.mWalks;
            break;
        }
    }
    return value;
}

// A batting statistic against one hand, or against both, for the player in a row.
int cDatabaseTableManager::GetBattingSplitStatByRow(int stat, unsigned int row, int set, int split) const
{
    if (split < ALL_STAT_SPLITS) {
        if (set <= STATS_THIS_YEAR)
            return mAuxiliaryTable.mGroups[set].mSubindexes[split]->ReadInt(stat, row);
        return GetBattingSplitStat(stat, FindAuxiliaryKeyBySecondValue(row), set, split);
    }
    return GetBattingSplitStatByRow(stat, row, set, SPLIT_LEFT) + GetBattingSplitStatByRow(stat, row, set, SPLIT_RIGHT);
}

// A pitching statistic of a player. Some of them are not kept for the minor leagues.
int cDatabaseTableManager::GetPitchingStat(int stat, unsigned int playerID, int set) const
{
    if (set <= STATS_THIS_YEAR) {
        cDatabaseIndex* index = mExtendedTable.mGroups[set].mIndex;
        return index->ReadInt(stat, index->FindIndexOrDefault(playerID));
    }
    DatabaseTreeAttachmentPayload year;
    mNodeTreeOwner->SumAttachmentKind2(playerID, GetYear(), GetStatSetLevel(set), year);
    switch (stat) {
    case PITCHING_GAMES:
        return year.mPitching.mGames;
    case PITCHING_INNINGS:
        return year.mPitching.mInnings;
    case PITCHING_OUTS:
        return year.mPitching.mOuts;
    case PITCHING_WINS:
        return year.mPitching.mWins;
    case PITCHING_LOSSES:
        return year.mPitching.mLosses;
    case PITCHING_EARNED_RUNS:
        return year.mPitching.mEarnedRuns;
    case PITCHING_SAVES:
        return year.mPitching.mSaves;
    case PITCHING_BLOWN_SAVES:
        return year.mPitching.mBlownSaves;
    case PITCHING_STARTS:
        return year.mPitching.mStarts;
    }
    return 0;
}

// A pitching average of a player.
float cDatabaseTableManager::GetPitchingAverage(int average, unsigned int playerID, int set) const
{
    float value = 0.0f;
    if (set <= STATS_THIS_YEAR) {
        switch (average) {
        case PITCHING_WALKS_PER_NINE: {
            float walks = GetPitchingSplitStat(PITCHING_WALKS, playerID, set, ALL_STAT_SPLITS);
            float innings = GetPitchingAverage(PITCHING_INNINGS_PITCHED, playerID, set);
            if (innings > 0.0f)
                value = walks / (innings * (1.0f / 9.0f));
            else
                value = 0.0f;
            break;
        }
        case PITCHING_STRIKEOUTS_PER_NINE: {
            float strikeouts = GetPitchingSplitStat(PITCHING_STRIKEOUTS, playerID, set, ALL_STAT_SPLITS);
            float innings = GetPitchingAverage(PITCHING_INNINGS_PITCHED, playerID, set);
            if (innings > 0.0f)
                value = strikeouts / (innings * (1.0f / 9.0f));
            else
                value = 0.0f;
            break;
        }
        case PITCHING_HITS_PER_NINE: {
            float hits = GetPitchingSplitAverage(PITCHING_HITS, playerID, set, ALL_STAT_SPLITS);
            float innings = GetPitchingAverage(PITCHING_INNINGS_PITCHED, playerID, set);
            if (innings > 0.0f)
                value = hits / (innings * (1.0f / 9.0f));
            else
                value = 0.0f;
            break;
        }
        case PITCHING_WALKS_HITS_PER_INNING: {
            float walks = GetPitchingSplitStat(PITCHING_WALKS, playerID, set, ALL_STAT_SPLITS);
            float hits = GetPitchingSplitAverage(PITCHING_HITS, playerID, set, ALL_STAT_SPLITS);
            float innings = GetPitchingAverage(PITCHING_INNINGS_PITCHED, playerID, set);
            if (innings > 0.0f)
                value = (walks + hits) / innings;
            else
                value = 0.0f;
            break;
        }
        default: {
            cDatabaseIndex* index = mExtendedTable.mGroups[set].mIndex;
            value = index->ReadFloat(average, index->FindIndexOrDefault(playerID));
            break;
        }
        }
    } else {
        DatabaseTreeAttachmentPayload year;
        mNodeTreeOwner->SumAttachmentKind2(playerID, GetYear(), GetStatSetLevel(set), year);
        switch (average) {
        case PITCHING_INNINGS_PITCHED:
            value = year.mPitching.mInnings + year.mPitching.mOuts * (1.0f / 3.0f);
            break;
        case PITCHING_WIN_PERCENTAGE:
            value = year.mPitching.GetWinningPercentage();
            break;
        case PITCHING_EARNED_RUN_AVERAGE: {
            float earnedRuns = year.mPitching.mEarnedRuns;
            float innings = year.mPitching.mInnings + year.mPitching.mOuts * (1.0f / 3.0f);
            if (innings > 0.0f)
                value = earnedRuns * 9.0f / innings;
            else
                value = 0.0f;
            break;
        }
        case PITCHING_WALKS_HITS_PER_INNING: {
            float walks = year.mPitching.mWalks;
            float hits = year.mPitching.mHits;
            float innings = year.mPitching.mInnings + year.mPitching.mOuts * (1.0f / 3.0f);
            if (innings > 0.0f)
                value = (walks + hits) / innings;
            else
                value = 0.0f;
            break;
        }
        case PITCHING_SAVE_CHANCES: {
            float saves = year.mPitching.mSaves;
            float blownSaves = year.mPitching.mBlownSaves;
            value = saves + blownSaves;
            break;
        }
        case PITCHING_WALKS_PER_NINE: {
            float walks = year.mPitching.mWalks;
            float innings = year.mPitching.mInnings + year.mPitching.mOuts * (1.0f / 3.0f);
            if (innings > 0.0f)
                value = walks * 9.0f / innings;
            else
                value = 0.0f;
            break;
        }
        case PITCHING_STRIKEOUTS_PER_NINE: {
            float strikeouts = year.mPitching.mStrikeouts;
            float innings = year.mPitching.mInnings + year.mPitching.mOuts * (1.0f / 3.0f);
            if (innings > 0.0f)
                value = strikeouts * 9.0f / innings;
            else
                value = 0.0f;
            break;
        }
        case PITCHING_HITS_PER_NINE: {
            float hits = year.mPitching.mHits;
            float innings = year.mPitching.mInnings + year.mPitching.mOuts * (1.0f / 3.0f);
            if (innings > 0.0f)
                value = hits * 9.0f / innings;
            else
                value = 0.0f;
            break;
        }
        }
    }
    return value;
}

// A pitching statistic for the pitcher in a row.
int cDatabaseTableManager::GetPitchingStatByRow(int stat, unsigned int row, int set) const
{
    int value;
    if (set > STATS_THIS_YEAR)
        value = GetPitchingStat(stat, FindExtendedKeyBySecondValue(row), set);
    else
        value = mExtendedTable.mGroups[set].mIndex->ReadInt(stat, row);
    return value;
}

// A pitching statistic of a player against one hand, or against both.
int cDatabaseTableManager::GetPitchingSplitStat(int stat, unsigned int playerID, int set, int split) const
{
    if (set <= STATS_THIS_YEAR) {
        if (split < ALL_STAT_SPLITS)
            return ReadPitchingSplit(stat, playerID, set, split);
        return ReadPitchingSplit(stat, playerID, set, SPLIT_RIGHT)
            + ReadPitchingSplit(stat, playerID, set, SPLIT_LEFT);
    }
    if (HasCareerSplit(split) == 1) {
        DatabaseTreeAttachmentPayload year;
        mNodeTreeOwner->SumAttachmentKind2(playerID, GetYear(), GetStatSetLevel(set), year);
        switch (stat) {
        case PITCHING_WALKS:
            return year.mPitching.mWalks;
        case PITCHING_STRIKEOUTS:
            return year.mPitching.mStrikeouts;
        case PITCHING_HOME_RUNS:
            return year.mPitching.mHomeRuns;
        }
    }
    return 0;
}

// A pitching average of a player against one hand, or against both. There is none for the years
// before.
float cDatabaseTableManager::GetPitchingSplitAverage(int average, unsigned int playerID, int set,
                                                     int split) const
{
    float value = 0.0f;
    if (set <= STATS_THIS_YEAR) {
        if (split < ALL_STAT_SPLITS) {
            value = ReadPitchingSplitAverage(average, playerID, set, split);
        } else {
            switch (average) {
            case PITCHING_OPPONENT_AVERAGE: {
                float hits = GetPitchingSplitAverage(PITCHING_HITS, playerID, set, split);
                int atBats = int(GetPitchingSplitAverage(PITCHING_AT_BATS, playerID, set, split));
                if (atBats != 0)
                    value = hits / atBats;
                break;
            }
            case PITCHING_OPPONENT_ON_BASE: {
                float hits = GetPitchingSplitAverage(PITCHING_HITS, playerID, set, split);
                float walks = GetPitchingSplitStat(PITCHING_WALKS, playerID, set, split);
                float hitBatters = GetPitchingSplitStat(PITCHING_HIT_BATTERS, playerID, set, split);
                float sacrificeFlies = GetPitchingSplitStat(PITCHING_SACRIFICE_FLIES, playerID, set, split);
                float atBats = GetPitchingSplitAverage(PITCHING_AT_BATS, playerID, set, split);
                float batters = atBats + walks + hitBatters + sacrificeFlies;
                value = 0.0f;
                if (batters > 0.0f)
                    value = (hits + walks + hitBatters) / batters;
                break;
            }
            case PITCHING_OPPONENT_SLUGGING: {
                float totalBases = GetPitchingSplitAverage(PITCHING_TOTAL_BASES, playerID, set, split);
                float atBats = GetPitchingSplitAverage(PITCHING_AT_BATS, playerID, set, split);
                value = 0.0f;
                if (atBats > 0.0f)
                    value = totalBases / atBats;
                break;
            }
            case PITCHING_OPPONENT_ON_BASE_PLUS_SLUGGING: {
                float onBase = GetPitchingSplitAverage(PITCHING_OPPONENT_ON_BASE, playerID, set, split);
                float slugging = GetPitchingSplitAverage(PITCHING_OPPONENT_SLUGGING, playerID, set, split);
                value = onBase + slugging;
                break;
            }
            default:
                value = ReadPitchingSplitAverage(average, playerID, set, SPLIT_RIGHT)
                    + ReadPitchingSplitAverage(average, playerID, set, SPLIT_LEFT);
                break;
            }
        }
    } else {
        // There is no such average for the minor leagues, so nothing uses the answer.
        int hasCareer = HasCareerSplit(split);
    }
    return value;
}

// A pitching statistic against one hand, or against both, for the pitcher in a row.
int cDatabaseTableManager::GetPitchingSplitStatByRow(int stat, unsigned int row, int set, int split) const
{
    if (split < ALL_STAT_SPLITS) {
        if (set <= STATS_THIS_YEAR)
            return mExtendedTable.mGroups[set].mSubindexes[split]->ReadInt(stat, row);
        return GetPitchingSplitStat(stat, FindExtendedKeyBySecondValue(row), set, split);
    }
    return GetPitchingSplitStatByRow(stat, row, set, SPLIT_LEFT)
        + GetPitchingSplitStatByRow(stat, row, set, SPLIT_RIGHT);
}

// Whether the organization of a team plays in this season.
int cDatabaseTableManager::IsTeamActive(unsigned int teamID) const
{
    unsigned int organization = GetOrganization(teamID);
    if (organization != 0 && ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization) != 0)
        return 1;
    return 0;
}

// Whether a team is one of the two all-star clubs.
int IsAllStarTeam(unsigned int teamID)
{
    unsigned int american = HashTableKey(gAmericanLeagueName);
    unsigned int national = HashTableKey(gNationalLeagueName);
    return teamID == american || teamID == national;
}

// Whether a team is one of the four that the game adds: legends, heroes and EA's own two.
int IsBonusTeam(unsigned int teamID)
{
    unsigned int legends = HashTableKey(gLegendsName);
    unsigned int heroes = HashTableKey(gHeroesName);
    unsigned int first = HashTableKey(gFirstEATeamName);
    unsigned int second = HashTableKey(gSecondEATeamName);
    return teamID == legends || teamID == heroes || teamID == first || teamID == second;
}

// Whether a team is outside the leagues.
int IsSpecialTeam(unsigned int teamID)
{
    return IsAllStarTeam(teamID) || IsBonusTeam(teamID);
}

// The organization that a team is a club of, at any level, or 0.
unsigned int cDatabaseTableManager::GetOrganization(unsigned int teamID) const
{
    if (teamID != 0) {
        for (unsigned int row = 0, count = CountPayloadRows(); row < count; ++row) {
            for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
                if (ReadPayloadReferenceByRow(GetLevelTeamField(level), row) == teamID)
                    return GetPayloadRowKey(row);
            }
        }
    }
    return 0;
}

// Goes through all the players that a profile can unlock.
void cDatabaseTableManager::UpdateUnlockedPlayers(int profile)
{
    for (int player = 0; player < NUM_UNLOCKABLE_PLAYERS; ++player)
        UpdateUnlockedPlayer(profile, player);
}

// Shows a player that a profile has unlocked in the rosters, or hides him. One who comes out is
// given a new birthday, so that he is 30 this year.
void cDatabaseTableManager::UpdateUnlockedPlayer(int profile, int player)
{
    if (profile == -1)
        return;
    if (lbl_8061977C->GetText(gUnlockablePlayerFirstNames[player]) == 0)
        return;

    char firstName[104];
    char lastName[104];
    USTR_strcpyW(firstName, lbl_8061977C->GetText(gUnlockablePlayerFirstNames[player]));
    USTR_strcpyW(lastName, lbl_8061977C->GetText(gUnlockablePlayerLastNames[player]));
    int row = GetPlayerRow(HashScopedTableKey(firstName, lastName));
    if (GetRowExtendedFlag(profile, player) == 1) {
        if (ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row) != 0) {
            WriteAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row, 0);
            int birthday = ReadAuxiliaryIntByRow(PLAYERATTRIB_BIRTHDAY, row);
            unsigned short birthYear = fn_80329FA0(birthday).year;
            unsigned short year = fn_80329FA0(GetCurrentDay()).year;
            unsigned short age = year - birthYear;
            if (age > UNLOCKED_PLAYER_AGE) {
                unsigned short years = age - UNLOCKED_PLAYER_AGE;
                WriteAuxiliaryIntByRow(PLAYERATTRIB_BIRTHDAY, row, birthday + YearsToDays(years));
            } else {
                unsigned short years = UNLOCKED_PLAYER_AGE - age;
                WriteAuxiliaryIntByRow(PLAYERATTRIB_BIRTHDAY, row, birthday - YearsToDays(years));
            }
        }
    } else {
        WriteAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row, 1);
    }
}

// The ballpark of a year's all-star game. The list starts in 2005 and repeats.
int GetAllStarBallpark(int year)
{
    unsigned short index = (year - FIRST_YEAR) % NUM_ALL_STAR_BALLPARKS;
    return gAllStarBallparks[index];
}

// The year of a date.
inline int GetDateYear(const PackedCalendarDate& date) { return date.year; }

// Whether the all-star game of a day's year is in a team's ballpark.
int HostsAllStarGame(int team, int day)
{
    return GetTeamBallpark(team) == GetAllStarBallpark(GetDateYear(fn_80329FA0(day)));
}

// Whether a team has a ballpark.
int HasBallpark(int team)
{
    return gTeamBallparks[team] >= 0;
}

// Whether a team has a second ballpark. No team in the game does.
int HasSecondBallpark(int team)
{
    return gTeamSecondBallparks[team] >= 0;
}

// The ballpark of a team, or 0.
int GetTeamBallpark(int team)
{
    int ballpark = 0;
    if (HasBallpark(team) == 1)
        ballpark = gTeamBallparks[team];
    return ballpark;
}

// The second ballpark of a team, or 0.
int GetTeamSecondBallpark(int team)
{
    if (HasSecondBallpark(team))
        return gTeamSecondBallparks[team];
    return 0;
}

// Whether a ballpark can be played in at a time of day.
int HasStadium(int ballpark, int timeOfDay)
{
    int stadium = -1;
    switch (timeOfDay) {
    case TIME_DAY:
        stadium = gDayStadiums[ballpark];
        break;
    case TIME_EVENING:
        stadium = gEveningStadiums[ballpark];
        break;
    case TIME_NIGHT:
        stadium = gNightStadiums[ballpark];
        break;
    }
    return stadium >= 0;
}

// The ballpark that a stadium model is of, or 0.
int GetStadiumBallpark(int stadium)
{
    for (int ballpark = 0; ballpark < NUM_BALLPARKS; ++ballpark) {
        for (int timeOfDay = TIME_DAY; timeOfDay <= TIME_NIGHT; ++timeOfDay) {
            if (GetStadium(ballpark, timeOfDay) == stadium)
                return ballpark;
        }
    }
    // The two of the minigames are in none of the lists. They count as a minor league ballpark.
    if (stadium == STADIUM_MIN1DAY || stadium == STADIUM_MIN2DAY)
        return MINIGAME_BALLPARK;
    return 0;
}

// Whether a ballpark is one of the 16 that are nobody's home.
int IsNeutralBallpark(int ballpark)
{
    return ballpark >= FIRST_NEUTRAL_BALLPARK && ballpark < FIRST_MINOR_LEAGUE_BALLPARK;
}

// Whether a ballpark is one of the nine that the minor league clubs share.
int IsMinorLeagueBallpark(int ballpark)
{
    return ballpark >= FIRST_MINOR_LEAGUE_BALLPARK && ballpark < PARK_OWNER;
}

// The team whose ballpark a stadium model is of, or 0. The flags ask for the first team in a
// ballpark without one, and for one team that stands for all of the minor league clubs.
int GetStadiumTeam(int stadium, int isNeutral, int isMinors)
{
    for (int team = 0; team < NUM_TEAMS; ++team) {
        if (HasBallpark(team)) {
            int ballpark = GetTeamBallpark(team);
            for (int timeOfDay = TIME_DAY; timeOfDay <= TIME_NIGHT; ++timeOfDay) {
                if (HasStadium(ballpark, timeOfDay) && GetStadium(ballpark, timeOfDay) == stadium)
                    return team;
            }
        }
    }
    for (int team = 0; team < NUM_TEAMS; ++team) {
        if (HasSecondBallpark(team)) {
            int ballpark = GetTeamSecondBallpark(team);
            for (int timeOfDay = TIME_DAY; timeOfDay <= TIME_NIGHT; ++timeOfDay) {
                if (HasStadium(ballpark, timeOfDay) && GetStadium(ballpark, timeOfDay) == stadium)
                    return team;
            }
        }
    }
    if (isNeutral && IsNeutralStadium(stadium))
        return 0;
    if (isMinors && stadium >= STADIUM_AAA1NITE && stadium <= STADIUM_AA03NITE)
        return MINOR_LEAGUE_TEAM;
    return 0;
}

// The stadium model of a ballpark at a time of day. A ballpark without one for that time gives the
// first it has, in the order evening, night, day.
int GetStadium(int ballpark, int timeOfDay)
{
    int stadium = -1;
    switch (timeOfDay) {
    case TIME_DAY:
        stadium = gDayStadiums[ballpark];
        break;
    case TIME_EVENING:
        stadium = gEveningStadiums[ballpark];
        break;
    case TIME_NIGHT:
        stadium = gNightStadiums[ballpark];
        break;
    }
    if (stadium < 0) {
        if (gEveningStadiums[ballpark] != -1)
            return gEveningStadiums[ballpark];
        if (gNightStadiums[ballpark] != -1)
            return gNightStadiums[ballpark];
        if (gDayStadiums[ballpark] != -1)
            return gDayStadiums[ballpark];
    }
    return stadium;
}

// The team at home in a ballpark, or 0. The flags are those of GetStadiumTeam.
int GetBallparkTeam(int ballpark, int isNeutral, int isMinors)
{
    for (int team = 0; team < NUM_TEAMS; ++team) {
        if (HasBallpark(team) && GetTeamBallpark(team) == ballpark)
            return team;
    }
    for (int team = 0; team < NUM_TEAMS; ++team) {
        if (HasSecondBallpark(team) && GetTeamSecondBallpark(team) == ballpark)
            return team;
    }
    if (isNeutral && IsNeutralBallpark(ballpark))
        return 0;
    if (isMinors && IsMinorLeagueBallpark(ballpark))
        return MINOR_LEAGUE_TEAM;
    return 0;
}

// Whether a stadium model is of a ballpark that is nobody's home.
int IsNeutralStadium(int stadium)
{
    int isNeutral = 0;
    switch (stadium) {
    case STADIUM_CROSDAY:
    case STADIUM_FORBDAY:
    case STADIUM_GRIFDAY:
    case STADIUM_POLODAY:
    case STADIUM_SHIBDAY:
    case STADIUM_SPOTDAY:
    case STADIUM_FENCDAY:
    case STADIUM_TIGRNITE:
    case STADIUM_ASTRDOME:
    case STADIUM_OLYMDOME:
    case STADIUM_VETEDAY:
    case STADIUM_QUALNITE:
    case STADIUM_CLEVDAY:
    case STADIUM_METPNITE:
    case STADIUM_HIRANITE:
    case STADIUM_CINEDAY:
        isNeutral = 1;
        break;
    }
    return isNeutral;
}

// Whether a stadium model is played with the overlays in coopov.big. They go with half of the
// ballparks that are nobody's home.
int UsesCoopOverlays(int stadium)
{
    int usesCoop = 0;
    switch (stadium) {
    case STADIUM_CROSDAY:
    case STADIUM_FORBDAY:
    case STADIUM_GRIFDAY:
    case STADIUM_POLODAY:
    case STADIUM_SHIBDAY:
    case STADIUM_SPOTDAY:
    case STADIUM_FENCDAY:
    case STADIUM_METPNITE:
        usesCoop = 1;
        break;
    }
    return usesCoop;
}

// Moves the players of a trade: takes them from their teams, then gives each side the other's. A
// player that the team has no room for goes to the first club of its organization that has some,
// from the top of the minors down and then the major league club.
void cDatabaseTableManager::CarryOutTrade(const DatabaseLinkRow* trade)
{
    unsigned int section;
    unsigned int i;
    for (section = 0; section < 2; ++section) {
        unsigned int count;
        for (i = 0, count = CountDatabaseLinkSectionWords(trade, section); i < count; ++i) {
            unsigned int player = GetDatabaseLinkSectionWord(trade, section, i);
            RemoveTeamPlayer(GetPlayerTeam(player), player);
        }
    }
    for (section = 0; section < 2; ++section) {
        unsigned int team = GetDatabaseLinkSectionKey(trade, section);
        unsigned int other = section == 0;
        unsigned int count;
        for (i = 0, count = CountDatabaseLinkSectionWords(trade, other); i < count; ++i) {
            unsigned int player = GetDatabaseLinkSectionWord(trade, other, i);
            if (CountTeamPlayers(team) < MAX_ROSTER_PLAYERS) {
                AddTeamPlayer(team, player);
            } else {
                unsigned int organization = GetOrganization(team);
                if (organization != 0) {
                    unsigned int majors = ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
                    unsigned int tripleA = ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
                    unsigned int doubleA = ReadPayloadIntByKey(ORG_TEAM_AA, organization);
                    unsigned int singleA = ReadPayloadIntByKey(ORG_TEAM_A, organization);
                    if (CountTeamPlayers(tripleA) < MAX_ROSTER_PLAYERS)
                        AddTeamPlayer(tripleA, player);
                    else if (CountTeamPlayers(doubleA) < MAX_ROSTER_PLAYERS)
                        AddTeamPlayer(doubleA, player);
                    else if (CountTeamPlayers(singleA) < MAX_ROSTER_PLAYERS)
                        AddTeamPlayer(singleA, player);
                    else if (CountTeamPlayers(majors) < MAX_ROSTER_PLAYERS)
                        AddTeamPlayer(majors, player);
                }
            }
        }
    }
    AppendLinkRow(trade);
    mOwnerFinances->UpdatePayroll();
}

// Adds a player that the game has made up, with a key from the name and the first free number
// after it. Pitchers get a row in the pitchers' table too.
unsigned int cDatabaseTableManager::AddPlayer(const char* firstName, const char* lastName, int position)
{
    unsigned int playerID = mAuxiliaryTable.FindFreeKey(HashScopedTableKey(firstName, lastName), 0);
    mAuxiliaryTable.InsertKey(playerID);
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
        mExtendedTable.InsertKey(playerID);
    WriteAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, playerID, 0);
    return playerID;
}

// Whether a batter bats right-handed against a pitcher. One who can do both does so against a
// left-hander.
int BatsRight(int throws, int bats)
{
    int batsRight = bats == HAND_RIGHT;
    if (bats == HAND_BOTH && throws == HAND_LEFT)
        batsRight = 1;
    return batsRight;
}

// The key of a player that the user can create, by his number.
unsigned int GetCreatedPlayerKey(int number)
{
    char firstName[64];
    char lastName[64];
    sprintf(firstName, "%dcreated%d", number, number * 4);
    sprintf(lastName, "%d,player%d", number, number * 4);
    return HashScopedTableKey(firstName, lastName);
}

// A player's own position.
int cDatabaseTableManager::GetPlayerPosition(unsigned int playerID) const
{
    return ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, playerID);
}

// Whether a player can play a position, by his first and second one.
int CanPlayPosition(int position, int firstPosition, int secondPosition)
{
    if (position < NUM_LINEUP_POSITIONS)
        return ((gPositionMasks[position] >> firstPosition) & 1) || ((gPositionMasks[position] >> secondPosition) & 1);
    return 0;
}

// Whether one position of a player is good enough for a place in the field.
int CanPlayPosition(int position, int ratedPosition)
{
    if (position < NUM_LINEUP_POSITIONS)
        return (gPositionMasks[position] >> ratedPosition) & 1;
    return 0;
}

// Reads the schedule of a level of play from the disc.
void cDatabaseTableManager::LoadSchedule(int level)
{
    LoadScheduleBuffer();
    switch (level) {
    case kTeamLevelMajor:
        fn_8052BAA8(mPairedRows[level], 0);
        break;
    case kTeamLevelAAA:
        fn_8052BAFC(mPairedRows[level], 0);
        break;
    case kTeamLevelAA:
        fn_8052BB50(mPairedRows[level], 0);
        break;
    case kTeamLevelA:
        fn_8052BBA4(mPairedRows[level], 0);
        break;
    }
    ReleaseScheduleBuffer();
}

// Puts a game that was just played on the schedule, its statistics with the players and its money
// with the owner. A major league game of the playoffs also counts for the awards.
void cDatabaseTableManager::RecordGame(cBackend* game)
{
    int level = game->mConditions->mLevel;
    fn_8052BF14(mPairedRows[level], game->mConditions->mSeasonGame, game);
    game->SaveToSeason();
    mOwnerFinances->RecordGame();
    if (cSeason::Get()->IsPlayoffs() == 1 && level == kTeamLevelMajor)
        cSeason::Get()->GetAwards()->GiveWorldTitle();
}

// Writes down what the user's player did in a minigame of spring training: what it was worth, by the
// hand of the pitcher in the batters' game.
void cDatabaseTableManager::RecordMiniGameAward(cBackend* game)
{
    int hand = 0;
    unsigned int player;
    int award;
    switch (cFESettings::Get()->mData.mUnk658) {
    case GAMEMODE_BATTINGMINIGAME2:
        player = game->GetTeam(TEAM_AWAY)->GetPlayerID(game->GetTeam(TEAM_AWAY)->GetCurrentBatterIndex());
        award = MINIGAME_BATTING;
        hand = game->GetTeam(TEAM_HOME)->GetPitchingHand();
        break;
    case GAMEMODE_PITCHINGMINIGAME:
        award = MINIGAME_PITCHING;
        player = game->GetTeam(TEAM_HOME)->GetPlayerAtPosition(POSITION_PITCHER);
        break;
    default:
        player = 0;
        award = MINIGAME_NONE;
        break;
    }
    if (player != 0 && award != MINIGAME_NONE) {
        int value = cSeason::Get()->GetAwardValue(player, award, hand, game->mGame.GetScore());
        AppendPayloadEntry(GetLabelRowWord(0), player, award, game->mGame.GetScore(), hand, value);
    }
}

// The games a team has won in a row, or lost when it is below 0. A team in no league has none.
int cDatabaseTableManager::GetStreak(unsigned int teamID) const
{
    int level = GetTeamLevel(teamID);
    if (level == kTeamLevelCount)
        return 0;
    int streak = 0;
    int isWinning = 0;
    for (unsigned int i = 0, count = mPairedRows[level]->GetCount(); i < count; ++i) {
        if (mPairedRows[level]->IsPlayed(i) == 1
            && (mPairedRows[level]->GetTeam(i, TEAM_HOME) == teamID
                || mPairedRows[level]->GetTeam(i, TEAM_AWAY) == teamID)) {
            unsigned int homeRuns = mPairedRows[level]->GetRuns(i, TEAM_HOME);
            unsigned int awayRuns = mPairedRows[level]->GetRuns(i, TEAM_AWAY);
            int hasWon;
            if (mPairedRows[level]->GetTeam(i, TEAM_HOME) == teamID && homeRuns > awayRuns)
                hasWon = 1;
            else if (mPairedRows[level]->GetTeam(i, TEAM_AWAY) == teamID && awayRuns > homeRuns)
                hasWon = 1;
            else
                hasWon = 0;
            if (hasWon == 1) {
                if (isWinning == 1) {
                    ++streak;
                } else {
                    streak = 1;
                    isWinning = 1;
                }
            } else if (isWinning == 1) {
                streak = -1;
                isWinning = 0;
            } else {
                --streak;
            }
        }
    }
    return streak;
}

// The runs a team has scored this season.
int cDatabaseTableManager::GetTeamRuns(unsigned int teamID) const
{
    int runs = 0;
    int level = GetTeamLevel(teamID);
    for (unsigned int i = 0, count = mPairedRows[level]->GetCount(); i < count; ++i) {
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            if (mPairedRows[level]->GetTeam(i, side) == teamID)
                runs += mPairedRows[level]->GetRuns(i, side);
        }
    }
    return runs;
}

// The runs it has allowed.
int cDatabaseTableManager::GetTeamRunsAllowed(unsigned int teamID) const
{
    int level = GetTeamLevel(teamID);
    int runs = 0;
    for (unsigned int i = 0, count = mPairedRows[level]->GetCount(); i < count; ++i) {
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            if (mPairedRows[level]->GetTeam(i, side == TEAM_HOME) == teamID)
                runs += mPairedRows[level]->GetRuns(i, side);
        }
    }
    return runs;
}

// The batting average of the players who are on a team now.
float cDatabaseTableManager::GetTeamBattingAverage(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    unsigned int atBats = 0;
    float hits = 0.0f;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPlayer(player) == 1) {
            hits += GetBattingAverage(BATTING_HITS, player, set, ALL_STAT_SPLITS);
            atBats += int(GetBattingAverage(BATTING_AT_BATS, player, set, ALL_STAT_SPLITS));
        }
    }
    float average = 0.0f;
    if (atBats != 0)
        average = hits / atBats;
    return average;
}

// The home runs of the players who are on a team now.
int cDatabaseTableManager::GetTeamHomeRuns(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int homeRuns = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPlayer(player) == 1)
            homeRuns += GetBattingSplitStat(BATTING_HOME_RUNS, player, set, ALL_STAT_SPLITS);
    }
    return homeRuns;
}

// The stolen bases of the players who are on a team now.
int cDatabaseTableManager::GetTeamSteals(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int steals = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPlayer(player) == 1)
            steals += GetBattingStat(BATTING_STEALS, player, set);
    }
    return steals;
}

// The errors of the players who are on a team now.
int cDatabaseTableManager::GetTeamErrors(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int errors = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPlayer(player) == 1)
            errors += ReadAuxiliarySlotIntByKey(FIELDING_ERRORS, player, set);
    }
    return errors;
}

// The fielding average of the players who are on a team now.
float cDatabaseTableManager::GetTeamFieldingAverage(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    unsigned int errors = 0;
    unsigned int putOuts = 0;
    unsigned int assists = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPlayer(player) == 1) {
            putOuts += ReadAuxiliarySlotIntByKey(FIELDING_PUT_OUTS, player, set);
            errors += ReadAuxiliarySlotIntByKey(FIELDING_ERRORS, player, set);
            assists += ReadAuxiliarySlotIntByKey(FIELDING_ASSISTS, player, set);
        }
    }
    float chances = float(putOuts) + float(assists) + float(errors);
    float average = 0.0f;
    if (chances > 0.0f)
        average = (float(putOuts) + float(assists)) / chances;
    return average;
}

// The strikeouts of the pitchers who are on a team now.
int cDatabaseTableManager::GetTeamStrikeouts(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int strikeouts = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPitcher(player) == 1)
            strikeouts += GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS);
    }
    return strikeouts;
}

// The saves of the pitchers who are on a team now.
int cDatabaseTableManager::GetTeamSaves(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int saves = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPitcher(player) == 1)
            saves += GetPitchingStat(PITCHING_SAVES, player, set);
    }
    return saves;
}

// The complete games of the pitchers who are on a team now.
int cDatabaseTableManager::GetTeamCompleteGames(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int completeGames = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPitcher(player) == 1)
            completeGames += GetPitchingStat(PITCHING_COMPLETE_GAMES, player, set);
    }
    return completeGames;
}

// The shutouts of the pitchers who are on a team now.
int cDatabaseTableManager::GetTeamShutouts(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    int shutouts = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPitcher(player) == 1)
            shutouts += GetPitchingStat(PITCHING_SHUTOUTS, player, set);
    }
    return shutouts;
}

// The earned run average of a team's pitchers.
float cDatabaseTableManager::GetTeamEarnedRunAverage(unsigned int teamID, int set) const
{
    const DatabaseIndexedRowStore* rosters = mKeyLookupTable.mIndexedRows;
    unsigned int count = rosters->GetWordCount(teamID);
    unsigned int earnedRuns = 0;
    unsigned int innings = 0;
    unsigned int outs = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rosters->GetWord(teamID, i);
        if (HasPitcher(player) == 1) {
            innings += GetPitchingStat(PITCHING_INNINGS, player, set);
            outs += GetPitchingStat(PITCHING_OUTS, player, set);
            earnedRuns += GetPitchingStat(PITCHING_EARNED_RUNS, player, set);
        }
    }
    float inningsPitched = innings + outs * (1.0f / 3.0f);
    float average = 0.0f;
    if (innings != 0 || outs != 0)
        average = earnedRuns * 9.0f / inningsPitched;
    return average;
}

// The team a player is on, by its roster or its disabled lists, or 0.
unsigned int cDatabaseTableManager::GetPlayerTeam(unsigned int playerID) const
{
    unsigned int numTeams = CountTeams();
    for (unsigned int i = 0; i < numTeams; ++i) {
        unsigned int team = FindLookupKeyByFirstValue(i);
        if (IsTeamActive(team) == 1) {
            for (unsigned int place = 0, count = CountTeamPlayers(team); place < count; ++place) {
                if (GetTeamPlayer(team, place) == playerID)
                    return team;
            }
            for (unsigned int list = 0; list < NUM_DISABLED_LISTS; ++list) {
                for (unsigned int place = 0, count = CountDisabledPlayers(team, list); place < count; ++place) {
                    if (GetDisabledPlayer(team, list, place) == playerID)
                        return team;
                }
            }
        }
    }
    return 0;
}

// Copies the tables that spring training changes.
void cDatabaseTableManager::PrepareSecondaryRows()
{
    mAuxiliaryTable.PrepareSecondaryRows();
    mExtendedTable.PrepareSecondaryRows();
    mKeyLookupTable.PrepareSecondaryRows();
}

// Drops the copies.
void cDatabaseTableManager::ClearSecondaryRows()
{
    mAuxiliaryTable.ClearSecondaryRows();
    mExtendedTable.ClearSecondaryRows();
    mKeyLookupTable.ClearSecondaryRows();
}

// What a player's overall rating is made from. The ratings are from 0 to 1.
struct PlayerOverall {
    int mPosition;              // 0x00
    int mStarPower;                 // 0x04 0 to 5
    float mStamina;             // 0x08
    float mFastballVelocity;                // 0x0C
    float mFastballControl;     // 0x10
    int mPitchTypes[4];         // 0x14 the pitches after the fastball; 0 for none
    float mPitchControl[4];     // 0x24
    float mPitchMovement[4];    // 0x34
    float mPower[2];            // 0x44 against each hand
    float mContact[2];          // 0x4C the same
    float mArmStrength;         // 0x54
    float mArmAccuracy;         // 0x58
    float mSpeed;               // 0x5C
    float mFielding;            // 0x60
};

// Weighs the ratings that count at a position. Those against right-handers count twice.
float CalculateOverall(const PlayerOverall* player)
{
    float overall = 0.0f;
    switch (player->mPosition) {
    case POSITION_PITCHER:
    case POSITION_RELIEVER: {
        float count = 0.0f;
        float total = 0.0f;
        float average = 0.0f;
        for (unsigned int i = 0; i < 4; ++i) {
            if (player->mPitchTypes[i] == 0)
                break;
            count += 1.0f;
            total += (player->mPitchControl[i] + player->mPitchMovement[i]) * 0.5f;
        }
        if (count >= 1.0f)
            average = total / count;
        if (player->mPosition == POSITION_PITCHER) {
            overall = player->mStamina * 0.3f + (player->mFastballVelocity + player->mFastballControl) / 2.0f * 0.25f
                + average * 0.3f + (player->mStarPower + 1) / 6.0f * 0.15f;
        } else {
            overall = player->mStamina * 0.2f + (player->mFastballVelocity + player->mFastballControl) / 2.0f * 0.3f
                + average * 0.35f + (player->mStarPower + 1) / 6.0f * 0.15f;
        }
        break;
    }
    case POSITION_CATCHER:
        overall = (player->mContact[1] * 2.0f + player->mContact[0]) / 3.0f * 0.25f
            + (player->mPower[1] * 2.0f + player->mPower[0]) / 3.0f * 0.3f + player->mArmAccuracy * 0.15f
            + player->mArmStrength * 0.15f + (player->mStarPower + 1) / 6.0f * 0.15f;
        break;
    case POSITION_FIRST_BASE:
    case POSITION_LEFT_FIELD:
    case POSITION_DESIGNATED_HITTER:
        overall = (player->mContact[1] * 2.0f + player->mContact[0]) / 3.0f * 0.4f
            + (player->mPower[1] * 2.0f + player->mPower[0]) / 3.0f * 0.45f
            + (player->mStarPower + 1) / 6.0f * 0.15f;
        break;
    case POSITION_SECOND_BASE:
    case POSITION_SHORTSTOP:
    case POSITION_CENTER_FIELD:
    case POSITION_OUTFIELD:
    case POSITION_INFIELD:
    case POSITION_UTILITY:
        overall = (player->mContact[1] * 2.0f + player->mContact[0]) / 3.0f * 0.3f
            + (player->mPower[1] * 2.0f + player->mPower[0]) / 3.0f * 0.2f + player->mSpeed * 0.15f
            + player->mFielding * 0.1f + player->mArmAccuracy * 0.1f + (player->mStarPower + 1) / 6.0f * 0.15f;
        break;
    case POSITION_THIRD_BASE:
    case POSITION_RIGHT_FIELD:
        overall = (player->mContact[1] * 2.0f + player->mContact[0]) / 3.0f * 0.3f
            + (player->mPower[1] * 2.0f + player->mPower[0]) / 3.0f * 0.3f + player->mFielding * 0.1f
            + player->mArmStrength * 0.15f + (player->mStarPower + 1) / 6.0f * 0.15f;
        break;
    }
    if (overall > 1.0f)
        overall = 1.0f;
    return overall;
}

// A player's overall rating, from 0 to 1: as he is in a game, or in the database without one.
// Nobody by that ID in the game gives 1.
float GetPlayerOverall(unsigned int playerID, cBackend* backend)
{
    cDatabaseTableManager* database = 0;
    if (!backend) {
        database = lbl_8061930C;
        if (!database)
            return 1.0f;
    }
    int row = 0;
    TeamSide playerSide = NUM_TEAM_SIDES;
    cInGameTeam* team = 0;
    PlayerOverall player;
    if (database) {
        row = database->GetPlayerRow(playerID);
        player.mPosition = database->ReadAuxiliaryIntByRow(PLAYERATTRIB_PRIMARY_POSITION, row);
        player.mStarPower = database->ReadAuxiliaryIntByRow(PLAYERATTRIB_STARPOWER, row);
    } else if (backend) {
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            team = backend->GetTeam(side);
            for (unsigned int i = 0; i < team->mRosterCount; ++i) {
                if (team->GetPlayerID(i) == playerID) {
                    playerSide = side;
                    row = i;
                    break;
                }
            }
            if (playerSide != NUM_TEAM_SIDES)
                break;
        }
        if (playerSide == NUM_TEAM_SIDES)
            return 1.0f;
        player.mPosition = team->GetPrimaryPosition(row);
        player.mStarPower = team->GetPlayerRating(PLAYERATTRIB_STARPOWER, row);
    }
    // The game always has its two clubs, so this is never true.
    if (backend && !team)
        return 1.0f;
    if (player.mPosition == POSITION_PITCHER || player.mPosition == POSITION_RELIEVER) {
        if (database) {
            int pitcherRow = database->GetPitcherRow(playerID);
            player.mStamina = database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_STAMINA, pitcherRow);
            player.mFastballVelocity =
                database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_FASTBALL_VELOCITY, pitcherRow);
            player.mFastballControl =
                database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_FASTBALL_CONTROL, pitcherRow);
            player.mPitchTypes[0] = database->ReadExtendedIntByRow(PITCHATTRIB_PITCH2_TYPE, pitcherRow);
            player.mPitchControl[0] = database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH2_CONTROL, pitcherRow);
            player.mPitchMovement[0] =
                database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH2_MOVEMENT, pitcherRow);
            player.mPitchTypes[1] = database->ReadExtendedIntByRow(PITCHATTRIB_PITCH3_TYPE, pitcherRow);
            player.mPitchControl[1] = database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH3_CONTROL, pitcherRow);
            player.mPitchMovement[1] =
                database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH3_MOVEMENT, pitcherRow);
            player.mPitchTypes[2] = database->ReadExtendedIntByRow(PITCHATTRIB_PITCH4_TYPE, pitcherRow);
            player.mPitchControl[2] = database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH4_CONTROL, pitcherRow);
            player.mPitchMovement[2] =
                database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH4_MOVEMENT, pitcherRow);
            player.mPitchTypes[3] = database->ReadExtendedIntByRow(PITCHATTRIB_PITCH5_TYPE, pitcherRow);
            player.mPitchControl[3] = database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH5_CONTROL, pitcherRow);
            player.mPitchMovement[3] =
                database->GetExtendedNormalizedFieldByRow(PITCHATTRIB_PITCH5_MOVEMENT, pitcherRow);
        } else if (team) {
            player.mStamina = team->GetPitcherNormalized(PITCHATTRIB_STAMINA, row);
            player.mFastballVelocity = team->GetPitcherNormalized(PITCHATTRIB_FASTBALL_VELOCITY, row);
            player.mFastballControl = team->GetPitcherNormalized(PITCHATTRIB_FASTBALL_CONTROL, row);
            player.mPitchTypes[0] = team->GetPitcherRating(PITCHATTRIB_PITCH2_TYPE, row);
            player.mPitchControl[0] = team->GetPitcherNormalized(PITCHATTRIB_PITCH2_CONTROL, row);
            player.mPitchMovement[0] = team->GetPitcherNormalized(PITCHATTRIB_PITCH2_MOVEMENT, row);
            player.mPitchTypes[1] = team->GetPitcherRating(PITCHATTRIB_PITCH3_TYPE, row);
            player.mPitchControl[1] = team->GetPitcherNormalized(PITCHATTRIB_PITCH3_CONTROL, row);
            player.mPitchMovement[1] = team->GetPitcherNormalized(PITCHATTRIB_PITCH3_MOVEMENT, row);
            player.mPitchTypes[2] = team->GetPitcherRating(PITCHATTRIB_PITCH4_TYPE, row);
            player.mPitchControl[2] = team->GetPitcherNormalized(PITCHATTRIB_PITCH4_CONTROL, row);
            player.mPitchMovement[2] = team->GetPitcherNormalized(PITCHATTRIB_PITCH4_MOVEMENT, row);
            player.mPitchTypes[3] = team->GetPitcherRating(PITCHATTRIB_PITCH5_TYPE, row);
            player.mPitchControl[3] = team->GetPitcherNormalized(PITCHATTRIB_PITCH5_CONTROL, row);
            player.mPitchMovement[3] = team->GetPitcherNormalized(PITCHATTRIB_PITCH5_MOVEMENT, row);
        }
    } else {
        if (database) {
            player.mPower[0] = database->GetAuxiliarySecondaryNormalizedFieldByRow(LRATTRIB_POWER, row, SPLIT_LEFT);
            player.mPower[1] = database->GetAuxiliarySecondaryNormalizedFieldByRow(LRATTRIB_POWER, row, SPLIT_RIGHT);
            player.mContact[0] = database->GetAuxiliarySecondaryNormalizedFieldByRow(LRATTRIB_CONTACT, row, SPLIT_LEFT);
            player.mContact[1] =
                database->GetAuxiliarySecondaryNormalizedFieldByRow(LRATTRIB_CONTACT, row, SPLIT_RIGHT);
            player.mArmStrength = database->GetAuxiliaryNormalizedFieldByRow(PLAYERATTRIB_THROWSTRENGTH, row);
            player.mArmAccuracy = database->GetAuxiliaryNormalizedFieldByRow(PLAYERATTRIB_THROWACCURACY, row);
            player.mSpeed = database->GetAuxiliaryNormalizedFieldByRow(PLAYERATTRIB_SPEED, row);
            player.mFielding = database->GetAuxiliaryNormalizedFieldByRow(PLAYERATTRIB_FIELDING, row);
        } else if (team) {
            player.mPower[0] = team->GetHandNormalized(LRATTRIB_POWER, row, SPLIT_LEFT);
            player.mPower[1] = team->GetHandNormalized(LRATTRIB_POWER, row, SPLIT_RIGHT);
            player.mContact[0] = team->GetHandNormalized(LRATTRIB_CONTACT, row, SPLIT_LEFT);
            player.mContact[1] = team->GetHandNormalized(LRATTRIB_CONTACT, row, SPLIT_RIGHT);
            player.mArmStrength = team->GetPlayerNormalized(PLAYERATTRIB_THROWSTRENGTH, row);
            player.mArmAccuracy = team->GetPlayerNormalized(PLAYERATTRIB_THROWACCURACY, row);
            player.mSpeed = team->GetPlayerNormalized(PLAYERATTRIB_SPEED, row);
            player.mFielding = team->GetPlayerNormalized(PLAYERATTRIB_FIELDING, row);
        }
    }
    return CalculateOverall(&player);
}

// The average of a staff member's ratings. Each kind has a table with four or five of them.
int cDatabaseTableManager::GetStaffRating(int kind, unsigned int staff) const
{
    int rating = 0;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        rating = ReadTable0IntByKey(MANAGER_HITTING, staff);
        rating += ReadTable0IntByKey(MANAGER_BASERUNNING, staff);
        rating += ReadTable0IntByKey(MANAGER_FIELDING, staff);
        rating += ReadTable0IntByKey(MANAGER_PITCHING, staff);
        rating /= 4;
        break;
    case STAFF_TABLE_HITTING_COACHES:
        rating = ReadTable1IntByKey(HITTINGCOACH_POWER, staff);
        rating += ReadTable1IntByKey(HITTINGCOACH_CONTACT, staff);
        rating += ReadTable1IntByKey(HITTINGCOACH_BUNTING, staff);
        rating += ReadTable1IntByKey(HITTINGCOACH_DISCIPLINE, staff);
        rating /= 4;
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        rating = ReadTable2IntByKey(PITCHINGCOACH_CONTROL, staff);
        rating += ReadTable2IntByKey(PITCHINGCOACH_CONTACT, staff);
        rating += ReadTable2IntByKey(PITCHINGCOACH_BUNTING, staff);
        rating += ReadTable2IntByKey(PITCHINGCOACH_BUNTING_2, staff);
        rating += ReadTable2IntByKey(PITCHINGCOACH_BUNTING_3, staff);
        rating /= 5;
        break;
    case STAFF_TABLE_SCOUTS:
        rating = ReadTable3IntByKey(SCOUT_HITTING, staff);
        rating += ReadTable3IntByKey(SCOUT_PITCHING, staff);
        rating += ReadTable3IntByKey(SCOUT_BASERUNNING, staff);
        rating += ReadTable3IntByKey(SCOUT_FIELDING, staff);
        rating += ReadTable3IntByKey(SCOUT_POTENTIAL, staff);
        rating /= 5;
        break;
    case STAFF_TABLE_TRAINERS:
        rating = ReadTable4IntByKey(TRAINER_RECOVERY, staff);
        rating += ReadTable4IntByKey(TRAINER_DURABILITY, staff);
        rating += ReadTable4IntByKey(TRAINER_ARMSTRENGTH, staff);
        rating += ReadTable4IntByKey(TRAINER_LEGSTRENGTH, staff);
        rating /= 4;
        break;
    }
    return rating;
}

// The level of play of a team, by its league.
int cDatabaseTableManager::GetTeamLevel(unsigned int teamID) const
{
    return GetLeagueLevel(ReadLookupIntByKey(TEAM_LEAGUE, teamID));
}

// Counts a team's players: pitchers and hitters, those who are hurt and those who are not.
void cDatabaseTableManager::CountHealthyPlayers(unsigned int teamID, int* hurtPitchers, int* pitchers,
                                                int* hurtHitters, int* hitters) const
{
    *hurtPitchers = 0;
    *pitchers = 0;
    *hurtHitters = 0;
    *hitters = 0;
    for (unsigned int i = 0, count = CountTeamPlayers(teamID); i < count; ++i) {
        unsigned int player = GetTeamPlayer(teamID, i);
        int injury = ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int days = ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        int isPitcher = IsPitcher(player);
        int isHurt = injury != 0 && days > 0;
        if (isPitcher) {
            if (isHurt)
                ++*hurtPitchers;
            else
                ++*pitchers;
        } else {
            if (isHurt)
                ++*hurtHitters;
            else
                ++*hitters;
        }
    }
}

// The same for all of an organization's teams.
void cDatabaseTableManager::CountOrganizationPlayers(unsigned int organization, int* hurtPitchers, int* pitchers,
                                                     int* hurtHitters, int* hitters) const
{
    *hurtPitchers = 0;
    *pitchers = 0;
    *hurtHitters = 0;
    *hitters = 0;
    int teamHurtPitchers = 0;
    int teamPitchers = 0;
    int teamHurtHitters = 0;
    int teamHitters = 0;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        unsigned int team = ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        CountHealthyPlayers(team, &teamHurtPitchers, &teamPitchers, &teamHurtHitters, &teamHitters);
        *hurtPitchers += teamHurtPitchers;
        *pitchers += teamPitchers;
        *hurtHitters += teamHurtHitters;
        *hitters += teamHitters;
    }
}

// Whether a team can do without another player: it has the pitchers and the hitters, and no more
// than one player in each of its disabled lists.
int cDatabaseTableManager::CanLosePlayer(unsigned int teamID) const
{
    int hurtPitchers = 0;
    int pitchers = 0;
    int hurtHitters = 0;
    int hitters = 0;
    CountHealthyPlayers(teamID, &hurtPitchers, &pitchers, &hurtHitters, &hitters);
    int canLose = pitchers >= MIN_HEALTHY_PITCHERS;
    if (hitters < MIN_HEALTHY_HITTERS)
        canLose = 0;
    for (int list = 0; list < NUM_DISABLED_LISTS; ++list) {
        if (CountDisabledPlayers(teamID, list) > 1)
            canLose = 0;
    }
    return canLose;
}

// Which of a team's four lineups to use: with the designated hitter or without, by the league and
// the rule that was chosen, and for the hand of the pitcher.
int cDatabaseTableManager::GetLineupType(int league, int pitcherHand, int designatedHitterRule) const
{
    if (league == LEAGUE_SPECIAL)
        league = LEAGUE_AMERICAN;
    int hasDesignatedHitter = (designatedHitterRule == DH_AMERICAN_LEAGUE && league == LEAGUE_AMERICAN)
        || (designatedHitterRule == DH_NATIONAL_LEAGUE && league == LEAGUE_NATIONAL)
        || designatedHitterRule == DH_ALWAYS;
    if (hasDesignatedHitter)
        return pitcherHand == HAND_RIGHT ? LINEUP_DH_VS_RIGHT : LINEUP_DH_VS_LEFT;
    return pitcherHand == HAND_RIGHT ? LINEUP_VS_RIGHT : LINEUP_VS_LEFT;
}

// The lineups of the two teams of a game. The league is that of the home team's major league club;
// a game in the minors has no designated hitter only when both clubs belong to the National League.
void cDatabaseTableManager::GetGameLineupTypes(unsigned int awayTeam, unsigned int homeTeam, int designatedHitterRule,
                                               int* awayLineup, int* homeLineup) const
{
    int awayLeague = ReadLookupIntByKey(TEAM_LEAGUE, awayTeam);
    int homeLeague = ReadLookupIntByKey(TEAM_LEAGUE, homeTeam);
    int awayHand = ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, GetNextStarter(awayTeam));
    int homeHand = ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, GetNextStarter(homeTeam));
    int homeLevel = GetLeagueLevel(homeLeague);
    int awayLevel = GetLeagueLevel(awayLeague);
    unsigned int homeOrganization = GetOrganization(homeTeam);
    unsigned int awayOrganization = GetOrganization(awayTeam);
    unsigned int homeMajors = ReadPayloadIntByKey(ORG_TEAM_MLB, homeOrganization);
    unsigned int awayMajors = ReadPayloadIntByKey(ORG_TEAM_MLB, awayOrganization);
    int homeMajorLeague = ReadLookupIntByKey(TEAM_LEAGUE, homeMajors);
    int awayMajorLeague = ReadLookupIntByKey(TEAM_LEAGUE, awayMajors);
    if (homeLevel == awayLevel && homeLevel != kTeamLevelMajor) {
        int isNational = 0;
        if (homeLeague == LEAGUE_SOUTHERN && awayLeague == LEAGUE_SOUTHERN)
            isNational = homeMajorLeague == LEAGUE_NATIONAL;
        else if (homeMajorLeague == LEAGUE_NATIONAL && awayMajorLeague == LEAGUE_NATIONAL)
            isNational = 1;
        if (isNational) {
            *awayLineup = GetLineupType(LEAGUE_NATIONAL, homeHand, designatedHitterRule);
            *homeLineup = GetLineupType(LEAGUE_NATIONAL, awayHand, designatedHitterRule);
        } else {
            *awayLineup = GetLineupType(LEAGUE_AMERICAN, homeHand, designatedHitterRule);
            *homeLineup = GetLineupType(LEAGUE_AMERICAN, awayHand, designatedHitterRule);
        }
    } else {
        *awayLineup = GetLineupType(homeMajorLeague, homeHand, designatedHitterRule);
        *homeLineup = GetLineupType(homeMajorLeague, awayHand, designatedHitterRule);
    }
}

// How many pitchers a team has.
int cDatabaseTableManager::CountPitchers(unsigned int teamID) const
{
    cDatabaseTableManager* database = lbl_8061930C;
    int pitchers = 0;
    for (unsigned int i = 0; i < database->CountTeamPlayers(teamID); ++i) {
        unsigned int player = database->GetTeamPlayer(teamID, i);
        if (player != 0 && database->IsPitcher(player))
            ++pitchers;
    }
    return pitchers;
}

// Offers a free agent's contract to an organization's teams, one after the other: first the team at
// a level and the ones above it, then the rest. Gives what came of the last one.
int cDatabaseTableManager::SignPlayer(unsigned int playerID, unsigned int organization, const cContract* contract,
                                      const cContract* demand, const cContract* lowest, int level)
{
    unsigned int teams[kTeamLevelCount];
    if (level == kTeamLevelA) {
        teams[0] = ReadPayloadIntByKey(ORG_TEAM_A, organization);
        teams[1] = ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        teams[2] = ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        teams[3] = ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    } else if (level == kTeamLevelAA) {
        teams[0] = ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        teams[1] = ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        teams[2] = ReadPayloadIntByKey(ORG_TEAM_A, organization);
        teams[3] = ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    } else if (level == kTeamLevelAAA) {
        teams[0] = ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        teams[1] = ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        teams[2] = ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        teams[3] = ReadPayloadIntByKey(ORG_TEAM_A, organization);
    } else {
        teams[0] = ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        teams[1] = ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        teams[2] = ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        teams[3] = ReadPayloadIntByKey(ORG_TEAM_A, organization);
    }
    int result = SIGNING_TOO_EXPENSIVE;
    for (DatabaseTeamLevel team = kTeamLevelMajor; team < kTeamLevelCount && result != SIGNING_DONE; ++team)
        result = SignPlayerWithTeam(playerID, teams[team], contract, demand, lowest);
    return result;
}

// Puts a free agent on a team, when the money and the roster allow it.
int cDatabaseTableManager::SignPlayerWithTeam(unsigned int playerID, unsigned int teamID,
                                              const cContract* contract, const cContract* demand,
                                              const cContract* lowest)
{
    cSeason* season = cSeason::Get();
    if (GetSavedGameOptions()->mUsesBudget == 1) {
        if (GetSalarySteps(contract->mSalary) > GetMoneySteps(GetMoneyLeft(GetOrganization(teamID))))
            return SIGNING_TOO_EXPENSIVE;
    }
    if (CountTeamPlayers(teamID) >= MAX_ROSTER_PLAYERS)
        return SIGNING_ROSTER_FULL;
    AddTeamPlayer(teamID, playerID);
    FixJerseyNumber(teamID, playerID);
    WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, playerID, GetSalarySteps(contract->mSalary));
    WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, playerID, contract->mYears);
    WriteAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, playerID, contract->mRole);
    SetContractAdjustments(playerID, contract, demand, lowest);
    AppendFirstLinkListRow(playerID, teamID, season->GetCurrentDay());
    if (cSeason::Get()->mKind == SEASON_OWNER && GetOrganization(teamID) == GetLabelRowWord(0))
        mOwnerFinances->UpdatePayroll();
    return SIGNING_DONE;
}

// Gives a player another contract with the team he is on. Only a raise has to fit in the budget.
int cDatabaseTableManager::ExtendContract(unsigned int playerID, const cContract* contract,
                                          const cContract* demand, const cContract* lowest)
{
    cSeason* season = cSeason::Get();
    unsigned int team = GetPlayerTeam(playerID);
    if (team != 0) {
        if (GetSavedGameOptions()->mUsesBudget == 1) {
            int oldSalary = ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, playerID);
            int raise = GetSalarySteps(contract->mSalary) - oldSalary;
            int moneyLeft = GetMoneySteps(GetMoneyLeft(GetOrganization(team)));
            if (raise > 0 && raise > moneyLeft)
                return SIGNING_TOO_EXPENSIVE;
        }
        WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, playerID, GetSalarySteps(contract->mSalary));
        WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, playerID, contract->mYears);
        WriteAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, playerID, contract->mRole);
        SetContractAdjustments(playerID, contract, demand, lowest);
        AppendFirstLinkListRow(playerID, team, season->GetCurrentDay());
    }
    if (cSeason::Get()->mKind == SEASON_OWNER && GetOrganization(team) == GetLabelRowWord(0))
        mOwnerFinances->UpdatePayroll();
    return SIGNING_DONE;
}

// Lets a player go. A club that a user runs keeps paying part of his salary: half of it this year,
// then less in each year that his contract had left.
void cDatabaseTableManager::ReleasePlayer(unsigned int playerID, unsigned int teamID)
{
    if (teamID == 0)
        teamID = GetPlayerTeam(playerID);
    if (teamID != 0) {
        int day = cSeason::Get()->GetCurrentDay();
        RemoveTeamPlayer(teamID, playerID);
        int years = ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, playerID);
        WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, playerID, 0);
        AppendSecondLinkListRow(playerID, teamID, day);
        unsigned int organization = GetOrganization(teamID);
        if (years > 0) {
            for (unsigned int i = 0; i < CountLabelRows(); ++i) {
                if (GetLabelRowWord(i) == organization) {
                    float salary = GetMoney(ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, playerID));
                    float thisYear = ReadPayloadValueByKey(ORG_PENALTY1, organization) * mMoneyStep;
                    float secondYear = ReadPayloadValueByKey(ORG_PENALTY2, organization) * mMoneyStep;
                    float thirdYear = ReadPayloadValueByKey(ORG_PENALTY3, organization) * mMoneyStep;
                    float fourthYear = ReadPayloadValueByKey(ORG_PENALTY4, organization) * mMoneyStep;
                    // The years are more than 0 here; the test above has seen to it.
                    if (years > 0)
                        thisYear += salary * 0.5f;
                    if (years > 1)
                        secondYear += salary * 0.3f;
                    if (years > 2)
                        thirdYear += salary * 0.2f;
                    if (years > 3)
                        fourthYear += salary * 0.1f;
                    // Half a dollar is added before the division into steps, where it rounds nothing. Half a
                    // step after it was probably meant.
                    WritePayloadValueByKey(ORG_PENALTY1, organization, int((thisYear + 0.5f) / mMoneyStep));
                    WritePayloadValueByKey(ORG_PENALTY2, organization, int((secondYear + 0.5f) / mMoneyStep));
                    WritePayloadValueByKey(ORG_PENALTY3, organization, int((thirdYear + 0.5f) / mMoneyStep));
                    WritePayloadValueByKey(ORG_PENALTY4, organization, int((fourthYear + 0.5f) / mMoneyStep));
                }
            }
        }
        if (cSeason::Get()->mKind == SEASON_OWNER && organization == GetLabelRowWord(0))
            mOwnerFinances->UpdatePayroll();
    }
}

// How content a player is with his contract: by its length, its money and his place on the team,
// each against what he asked for.
void cDatabaseTableManager::SetContractAdjustments(unsigned int playerID, const cContract* contract,
                                                   const cContract* demand, const cContract* lowest)
{
    WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACTYEARADJ, playerID, contract->mYears >= demand->mYears ? 2 : 0);
    int morale = 1;
    if (contract->mSalary >= demand->mSalary)
        morale = 2;
    else if (contract->mSalary <= lowest->mSalary)
        morale = 0;
    WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACTVALUEADJ, playerID, morale);
    int roles = Min(Max(lowest->mRole - contract->mRole, -2), 2);
    // The table gives each place back as it is: the worst role, two below the promise, is 0.
    const int roleMorale[5] = {0, 1, 2, 3, 4};
    WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACTROLEADJ, playerID, roleMorale[roles + 2]);
}

// The salary that a number of steps stands for.
float cDatabaseTableManager::GetSalary(int steps) const
{
    float salary = mSalaryBase;
    salary += steps * mSalaryStep;
    return salary;
}

// The salary of the highest step.
float cDatabaseTableManager::GetMaximumSalary() const
{
    return GetSalary(GetAuxiliaryFieldMaximum(PLAYERATTRIB_SALARY));
}

// The steps that a salary is stored in.
int cDatabaseTableManager::GetSalarySteps(float salary) const
{
    salary -= mSalaryBase;
    return int(salary / mSalaryStep);
}

// The salary that a number of steps stands for on the staff's own scale.
float cDatabaseTableManager::GetStaffSalary(int steps) const
{
    float salary = mStaffSalaryBase;
    salary += steps * mStaffSalaryStep;
    return salary;
}

// The steps that a salary of the staff is stored in.
int cDatabaseTableManager::GetStaffSalarySteps(float salary) const
{
    salary -= mStaffSalaryBase;
    return int(salary / mStaffSalaryStep);
}

// The money an organization can spend on its players.
float cDatabaseTableManager::GetBudget(unsigned int organization) const
{
    float budget = GetMoney(ReadPayloadValueByKey(ORG_BUDGET, organization));
    return budget;
}

// What an organization owes to the players it has let go, this year (0) or in one of the next three.
float cDatabaseTableManager::GetPenalty(unsigned int organization, int year) const
{
    int field = year == 0 ? ORG_PENALTY1 : year == 1 ? ORG_PENALTY2 : year == 2 ? ORG_PENALTY3 : ORG_PENALTY4;
    float money = ReadPayloadValueByKey(field, organization) * mMoneyStep;
    return money;
}

// What an organization pays its staff in owner mode. The other modes have no staff to pay.
float cDatabaseTableManager::GetStaffPayroll(unsigned int organization) const
{
    if (!cFESettings::Get()->IsOwner())
        return 0.0f;
    cDatabaseTableManager* database = lbl_8061930C;
    float payroll = 0.0f;
    for (eStaffTable kind = STAFF_TABLE_MANAGERS; kind <= STAFF_TABLE_TRAINERS; ++kind) {
        for (int i = 0, count = CountStaffPositions(kind); i < count; ++i) {
            unsigned int staff = database->ReadPayloadReferenceByKey(GetStaffField(GetStaffPosition(kind, i)),
                                                                     organization);
            if (staff != 0 && GetStaffContractYears(kind, staff) > 0)
                payroll += ::GetStaffSalary(kind, staff);
        }
    }
    return payroll;
}

// What an organization pays its players, the ones it has let go included.
float cDatabaseTableManager::GetPlayerPayroll(unsigned int organization) const
{
    float payroll = 0.0f;
    cPlayerList<MAX_ORGANIZATION_PLAYERS> players;
    ListOrganizationPlayers(&players, organization);
    for (unsigned int i = 0, count = players.GetCount(); i < count; ++i) {
        unsigned int player = players[i];
        if (HasPlayer(player) && ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player) > 0)
            payroll += GetSalary(ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
    }
    float penalty = GetPenalty(organization, 0);
    payroll += penalty;
    return payroll;
}

// Everything an organization pays. A debug setting can put another number in its place.
float cDatabaseTableManager::GetPayroll(unsigned int organization) const
{
    if (!gUsesForcedPayroll) {
        float payroll = 0.0f;
        payroll += GetPlayerPayroll(organization);
        payroll += GetStaffPayroll(organization);
        return payroll;
    }
    return gForcedPayroll;
}

// The money an organization has left.
float cDatabaseTableManager::GetMoneyLeft(unsigned int organization) const
{
    float budget = GetBudget(organization);
    float payroll = GetPayroll(organization);
    float moneyLeft = budget - payroll;
    return moneyLeft;
}

// The amount that a number of steps of an organization's money stands for.
float cDatabaseTableManager::GetMoney(int steps) const
{
    return GetSalaryBase() + steps * GetMoneyStep();
}

// The steps that an amount of an organization's money is stored in.
int cDatabaseTableManager::GetMoneySteps(float money) const
{
    return int((money - mSalaryBase) / mMoneyStep);
}

// Empties the row of a player who is in the database.
void cDatabaseTableManager::ClearPlayerRow(unsigned int playerID)
{
    if (mAuxiliaryTable.HasKey(playerID) == 1)
        mAuxiliaryTable.ClearRow(playerID);
}

// Empties the row of a pitcher who is in the database.
void cDatabaseTableManager::ClearPitcherRow(unsigned int playerID)
{
    if (mExtendedTable.HasKey(playerID) == 1)
        mExtendedTable.ClearRow(playerID);
}

// The row of a team, or -1.
int cDatabaseTableManager::GetTeamRow(unsigned int teamID) const
{
    int row;
    int unused;
    mKeyLookupTable.FindValues(row, unused, teamID);
    return row;
}

// The row of a player, or -1.
int cDatabaseTableManager::GetPlayerRow(unsigned int playerID) const
{
    int row;
    int unused;
    mAuxiliaryTable.FindValues(row, unused, playerID);
    return row;
}

// The row of a pitcher, or -1.
int cDatabaseTableManager::GetPitcherRow(unsigned int playerID) const
{
    int row;
    int unused;
    mExtendedTable.FindValues(row, unused, playerID);
    return row;
}

// Whether a player is a pitcher by his own position.
int cDatabaseTableManager::IsPitcher(unsigned int playerID) const
{
    int position = ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, playerID);
    return position == POSITION_PITCHER || position == POSITION_RELIEVER;
}

// Makes every player fresh, heals every player, or both. The table is long, so the other work of
// the game gets a turn now and then.
void cDatabaseTableManager::ResetPlayerConditions(int conditions)
{
    unsigned int count = CountAuxiliaryTableRows();
    int fresh = GetAuxiliaryFieldMaximum(PLAYERATTRIB_ENERGYLEVEL);
    for (unsigned int row = 0; row < count; ++row) {
        if (row % ROWS_PER_TURN == 0)
            SYNCTASK_run(0);
        if (conditions & RESET_FRESHNESS) {
            WriteAuxiliaryIntByRow(PLAYERATTRIB_ENERGYLEVEL, row, fresh);
            WriteAuxiliaryIntByRow(PLAYERATTRIB_PLAYEDTODAY, row, 0);
        }
        if (conditions & RESET_INJURIES) {
            WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, row, 0);
            WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, row, 0);
        }
    }
}

// Gives every pitcher his full energy, which is his stamina.
void cDatabaseTableManager::ResetPitcherEnergy()
{
    for (unsigned int row = 0, count = CountExtendedTableRows(); row < count; ++row) {
        if (row % ROWS_PER_TURN == 0)
            SYNCTASK_run(0);
        WriteExtendedIntByRow(PITCHATTRIB_CURRENT_STAMINA_NL, row, ReadExtendedIntByRow(PITCHATTRIB_STAMINA, row));
    }
}

// How fresh a player is. He stays as fresh as can be when the game leaves tiredness out.
int cDatabaseTableManager::GetFreshness(unsigned int playerID) const
{
    if (mSettings->mPlayersTire == 1) {
        cDatabaseIndex* index = mAuxiliaryTable.mIndex;
        return index->ReadInt(PLAYERATTRIB_ENERGYLEVEL, index->FindIndexOrDefault(playerID));
    }
    return mAuxiliaryTable.mIndex->GetFieldMaximum(PLAYERATTRIB_ENERGYLEVEL);
}

// The same for the player in a row.
int cDatabaseTableManager::GetFreshnessByRow(unsigned int row) const
{
    if (mSettings->mPlayersTire == 1)
        return mAuxiliaryTable.mIndex->ReadInt(PLAYERATTRIB_ENERGYLEVEL, row);
    return mAuxiliaryTable.mIndex->GetFieldMaximum(PLAYERATTRIB_ENERGYLEVEL);
}

// A rating of a player as tired as he is: speed and fielding suffer, and at the plate contact and
// power.
int cDatabaseTableManager::GetTiredRating(int rating, unsigned int playerID, int value) const
{
    if (rating == PLAYERATTRIB_SPEED)
        return TireBatting(value, mAuxiliaryTable.FindFirstValue(playerID));
    if (rating == PLAYERATTRIB_FIELDING)
        return TireFielding(value, mAuxiliaryTable.FindFirstValue(playerID));
    return value;
}

// The same for a rating against one hand.
int cDatabaseTableManager::GetTiredHandRating(int rating, unsigned int playerID, int value) const
{
    if (rating == LRATTRIB_CONTACT || rating == LRATTRIB_POWER)
        return TireBatting(value, mAuxiliaryTable.FindFirstValue(playerID));
    return value;
}

// A rating of the player in a row, as tired as he is.
int cDatabaseTableManager::GetTiredRatingByRow(int rating, unsigned int row, int value) const
{
    if (rating == PLAYERATTRIB_SPEED)
        return TireBatting(value, row);
    if (rating == PLAYERATTRIB_FIELDING)
        return TireFielding(value, row);
    return value;
}

// The same for a rating against one hand.
int cDatabaseTableManager::GetTiredHandRatingByRow(int rating, unsigned int row, int value) const
{
    if (rating == LRATTRIB_CONTACT || rating == LRATTRIB_POWER)
        return TireBatting(value, row);
    return value;
}

// Puts a value in one of the 25 columns of the value bank.
void cDatabaseTableManager::SetBankValue(unsigned int column, unsigned int entry, float value)
{
    fn_8052A404(mValueBank->GetColumn(column), entry, value);
}

// Reads a value of the value bank back.
float cDatabaseTableManager::GetBankValue(unsigned int column, unsigned int entry) const
{
    return fn_8052A894(mValueBank->GetColumn(column), entry);
}

// The year of the season, by the first game of the schedule.
int cDatabaseTableManager::GetYear() const
{
    int year = FIRST_YEAR;
    if (mPairedRows[0])
        year = fn_80329FA0(mPairedRows[0]->GetDay(0)).year;
    return year;
}

// Whether the tree of careers can answer for a split. It does not keep the hands apart: both together
// are there, and while a club's players are copied for a game the first hand stands for both.
int cDatabaseTableManager::HasCareerSplit(int split) const
{
    int hasCareer = 0;
    switch (split) {
    case SPLIT_LEFT:
    case SPLIT_RIGHT:
        if (mIsCopyingPlayers == 1 && split == SPLIT_LEFT)
            hasCareer = 1;
        break;
    case ALL_STAT_SPLITS:
        hasCareer = 1;
        break;
    }
    return hasCareer;
}

// The player on a team, other than one, who wears a number; 0 for nobody.
unsigned int cDatabaseTableManager::FindPlayerByNumber(unsigned int teamID, unsigned int exceptPlayer, int number) const
{
    for (unsigned char place = 0; place < CountTeamPlayers(teamID); ++place) {
        unsigned int player = GetTeamPlayer(teamID, place);
        if (player != 0 && player != exceptPlayer && ReadAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, player) == number)
            return player;
    }
    return 0;
}

// The free number closest above one, or else below it. A team that has none leaves it as it is.
int cDatabaseTableManager::FindFreeNumber(unsigned int teamID, int number) const
{
    for (int above = number + 1; above <= MAX_JERSEY_NUMBER; ++above) {
        if (!IsNumberTaken(teamID, above))
            return above;
    }
    for (int below = number - 1; below >= 0; --below) {
        if (!IsNumberTaken(teamID, below))
            return below;
    }
    return number;
}

// Gives a player who has joined a team another number when somebody wears his.
void cDatabaseTableManager::FixJerseyNumber(unsigned int teamID, unsigned int playerID)
{
    int number = ReadAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, playerID);
    if (FindPlayerByNumber(teamID, playerID, number) != 0)
        WriteAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, playerID, FindFreeNumber(teamID, number));
}

// What tiredness takes off speed, contact and power, below 60 points of freshness.
int cDatabaseTableManager::TireBatting(int value, unsigned int row) const
{
    int freshness = GetFreshnessByRow(row);
    if (freshness < FIRST_TIRED_FRESHNESS) {
        int tired = value - gBattingTiredness[freshness / 10];
        if (tired < 0)
            tired = 0;
        value = tired;
    }
    return value;
}

// What tiredness takes off fielding, below 60 points of freshness.
int cDatabaseTableManager::TireFielding(int value, unsigned int row) const
{
    int freshness = GetFreshnessByRow(row);
    if (freshness < FIRST_TIRED_FRESHNESS) {
        int tired = value - gFieldingTiredness[freshness / 10];
        if (tired < 0)
            tired = 0;
        value = tired;
    }
    return value;
}

// The profile of the user with a controller.
int cDatabaseTableManager::GetControllerProfile(int controller) const
{
    return mRows->GetControllerProfile(controller);
}

// Gives a controller to a user. The players that the profile has unlocked join their teams.
void cDatabaseTableManager::SetControllerProfile(int controller, int profile)
{
    mRows->SetControllerProfile(controller, profile);
    UpdateUnlockedPlayers(profile);
}

// Keeps the high scores of a minigame with the profile of each user who played it. A game that was
// cut short does not count.
void cDatabaseTableManager::SaveHighScores()
{
    cBackend* game = lbl_806192E0->mGames[0];
    int mode = cFESettings::Get()->mData.mUnk658;
    int homeController = game->mSettings->GetController(TEAM_HOME);
    int awayController = game->mSettings->GetController(TEAM_AWAY);
    int hasNoHome = homeController == -1;
    int hasNoAway = awayController == -1;
    if ((mode == GAMEMODE_BATTINGMINIGAME2 || mode == GAMEMODE_PITCHINGMINIGAME) && !game->mConditions->mShortGame) {
        if (!hasNoHome && lbl_8061930C->GetControllerProfile(homeController) != -1) {
            const cHighScores* scores = &lbl_806192E0->mGames[0]->mConditions->mHighScores;
            lbl_8061930C->GetStoredRowPayload(lbl_8061930C->GetControllerProfile(homeController))->Copy(scores);
        }
        if (!hasNoAway && lbl_8061930C->GetControllerProfile(awayController) != -1) {
            const cHighScores* scores = &lbl_806192E0->mGames[0]->mConditions->mHighScores;
            lbl_8061930C->GetStoredRowPayload(lbl_8061930C->GetControllerProfile(awayController))->Copy(scores);
        }
    }
}

// Takes a pitcher out of a team's long relievers. The ones behind move up.
void cDatabaseTableManager::RemoveLongReliever(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].RemoveLongReliever(playerID);
}

// Puts a pitcher at a place among a team's long relievers.
void cDatabaseTableManager::SetLongReliever(unsigned int teamID, unsigned int place, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].SetReliever(RELIEF_LONG, place, playerID);
}

// The long reliever at a place on a team.
unsigned int cDatabaseTableManager::GetLongReliever(unsigned int teamID, unsigned int place) const
{
    return mKeyLookupTable.mIndexedRows->GetReliever(teamID, RELIEF_LONG, place);
}

// Puts a pitcher at the end of a team's middle relievers if there is room.
void cDatabaseTableManager::AddMiddleReliever(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].AddReliever(RELIEF_MIDDLE, playerID);
}

// Takes a pitcher out of a team's middle relievers. The ones behind move up.
void cDatabaseTableManager::RemoveMiddleReliever(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].RemoveMiddleReliever(playerID);
}

// Puts a pitcher at a place among a team's middle relievers.
void cDatabaseTableManager::SetMiddleReliever(unsigned int teamID, unsigned int place, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].SetReliever(RELIEF_MIDDLE, place, playerID);
}

// The middle reliever at a place on a team.
unsigned int cDatabaseTableManager::GetMiddleReliever(unsigned int teamID, unsigned int place) const
{
    return mKeyLookupTable.mIndexedRows->GetReliever(teamID, RELIEF_MIDDLE, place);
}

// Puts a pitcher at the end of a team's setup men if there is room.
void cDatabaseTableManager::AddSetupMan(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].AddReliever(RELIEF_SETUP, playerID);
}

// Puts a pitcher at a place among a team's setup men.
void cDatabaseTableManager::SetSetupMan(unsigned int teamID, unsigned int place, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].SetReliever(RELIEF_SETUP, place, playerID);
}

// The setup man at a place on a team.
unsigned int cDatabaseTableManager::GetSetupMan(unsigned int teamID, unsigned int place) const
{
    return mKeyLookupTable.mIndexedRows->GetReliever(teamID, RELIEF_SETUP, place);
}

// Puts a pitcher at the end of a team's closers if there is room.
void cDatabaseTableManager::AddCloser(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].AddReliever(RELIEF_CLOSER, playerID);
}

// Takes a pitcher out of a team's closers. The ones behind move up.
void cDatabaseTableManager::RemoveCloser(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].RemoveCloser(playerID);
}

// Puts a pitcher at a place among a team's closers.
void cDatabaseTableManager::SetCloser(unsigned int teamID, unsigned int place, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].SetReliever(RELIEF_CLOSER, place, playerID);
}

// The closer at a place on a team.
unsigned int cDatabaseTableManager::GetCloser(unsigned int teamID, unsigned int place) const
{
    return mKeyLookupTable.mIndexedRows->GetReliever(teamID, RELIEF_CLOSER, place);
}

// The player who has a position in one of a team's four lineups. The pitcher is the next starter.
unsigned int cDatabaseTableManager::GetFielder(unsigned int teamID, unsigned int lineup, int position) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].GetFielder(lineup, position);
}

// Finds the position of a player in one of a team's lineups.
int cDatabaseTableManager::FindFielder(unsigned int teamID, unsigned int playerID, unsigned int lineup,
                                       PlayerPosition* position) const
{
    for (PlayerPosition i = POSITION_PITCHER; i < CountPositions(teamID, lineup); ++i) {
        if (GetFielder(teamID, lineup, i) == playerID) {
            *position = i;
            return 1;
        }
    }
    return 0;
}

// The player who bats at a place in one of a team's lineups.
unsigned int cDatabaseTableManager::GetBatter(unsigned int teamID, unsigned int lineup, unsigned int spot) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].GetBatter(lineup, spot);
}

// The roster place of the player who bats at a place in one of a team's lineups.
unsigned char cDatabaseTableManager::GetBatterIndex(unsigned int teamID, unsigned int lineup, unsigned int spot) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].GetBatterIndex(lineup, spot);
}

// Makes the first rested pitcher of a team's rotation its next starter.
void cDatabaseTableManager::ChooseNextStarter(unsigned int teamID, int unk)
{
    fn_8053AD1C(mKeyLookupTable.mIndexedRows->GetRow(teamID), unk);
}

// The player at a place on a team.
unsigned int cDatabaseTableManager::GetTeamPlayer(unsigned int teamID, unsigned char place) const
{
    return mKeyLookupTable.mIndexedRows->GetWord(teamID, place);
}

// Adds a player to a team if there is room.
void cDatabaseTableManager::AddTeamPlayer(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].mPlayers.Append(playerID);
}

// What is wrong with a team's roster, if anything.
int cDatabaseTableManager::GetRosterProblem(unsigned int teamID) const
{
    return fn_8053B064(mKeyLookupTable.mIndexedRows->GetRow(teamID));
}

// How many days a player has left on one of a team's two disabled lists.
int cDatabaseTableManager::GetDisabledDaysLeft(unsigned int teamID, unsigned int list, unsigned int playerID,
                                               int day) const
{
    return fn_8053BAD0(mKeyLookupTable.mIndexedRows->GetRow(teamID), list, playerID, day);
}

// The runs a team scored in an inning of a game of the season.
int cDatabaseTableManager::GetGameInningRuns(unsigned int game, int side, unsigned char inning, int level) const
{
    return mPairedRows[level]->GetInningRuns(game, side, inning);
}

// The runs a team scored in a game of the season.
int cDatabaseTableManager::GetGameRuns(unsigned int game, int side, int level) const
{
    return mPairedRows[level]->GetRuns(game, side);
}

// The hits a team had in a game of the season.
int cDatabaseTableManager::GetGameHits(unsigned int game, int side, int level) const
{
    return mPairedRows[level]->GetHits(game, side);
}

// The errors a team made in a game of the season.
int cDatabaseTableManager::GetGameErrors(unsigned int game, int side, int level) const
{
    return mPairedRows[level]->GetErrors(game, side);
}

// The day and time of the next game of the season. The four levels have schedules of their own, so
// it is the first of their next games, or once every level is done, the last of their last games.
void cDatabaseTableManager::GetCurrentDayAndTime(int* day, int* time) const
{
    DatabasePairedRowBoundary next(-1, -1, 1);
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        DatabasePairedRowBoundary game = mPairedRows[level]->GetCodeBoundary();
        int isLater = game.mDay > next.mDay;
        if (game.mDay == next.mDay)
            isLater = game.mTime > next.mTime;
        if (isLater == 1) {
            if (next.mIsOver == 1)
                next = game;
        } else if (game.mIsOver == 0) {
            next = game;
        }
    }
    if (day)
        *day = next.mDay;
    if (time)
        *time = next.mTime;
}

// Sets the kind of game that is played.
void cDatabaseTableManager::SetGameMode(int mode)
{
    mSettings->SetGameMode(mode);
}

// The kind of game that is played.
int cDatabaseTableManager::GetGameMode() const
{
    return mSettings->GetGameMode();
}

// The settings of the game that is played, which are saved with the database.
cGameSettings* cDatabaseTableManager::GetSavedGameOptions()
{
    return mSettings;
}

// Drops the players who are no longer on one of an organization's four teams from the lists by
// position that the user keeps for it.
void cDatabaseTableManager::DropLostPlayers(unsigned int organization)
{
    fn_8052FC4C(mPayloadTable.mPayloadStore, organization);
}

// How many rows the teams have.
unsigned int cDatabaseTableManager::CountTeamRows() const
{
    return mKeyLookupTable.mIndex->GetKeyCount();
}

// Finds the organization a person works for, and the job. Without one the answer is 0 and the job
// STAFF_POSITION_COUNT.
unsigned int cDatabaseTableManager::GetStaffOrganization(int kind, unsigned int staff, eStaffPosition* position) const
{
    for (unsigned int row = 0; row < CountPayloadRows(); ++row) {
        if (ReadPayloadIntByRow(ORG_IS_FRANCHISE, row)) {
            for (int i = 0, count = CountStaffPositions(kind); i < count; ++i) {
                eStaffPosition job = GetStaffPosition(kind, i);
                if (ReadPayloadValueByRow(GetStaffField(job), row) == staff) {
                    if (position)
                        *position = job;
                    return GetPayloadRowKey(row);
                }
            }
        }
    }
    if (position)
        *position = STAFF_POSITION_COUNT;
    return 0;
}

// Takes a person out of every organization. A manager leaves the database too, and the answer is
// then 1 if there was one.
int cDatabaseTableManager::RemoveStaff(int kind, unsigned int staff)
{
    int isErased = 0;
    RemoveFromOrganizations(kind, staff);
    if (kind == STAFF_TABLE_MANAGERS)
        isErased = mManagerTable.EraseRow(staff);
    return isErased;
}

// Leaves every job that a person has open.
void cDatabaseTableManager::RemoveFromOrganizations(int kind, unsigned int staff)
{
    int count = CountStaffPositions(kind);
    for (unsigned int row = 0; row < CountPayloadRows(); ++row) {
        for (int i = 0; i < count; ++i) {
            int field = GetStaffField(GetStaffPosition(kind, i));
            if (ReadPayloadValueByRow(field, row) == staff)
                WritePayloadValueByRow(field, row, 0);
        }
    }
}

// Leaves every job in every organization open, for a draft of the staff.
void cDatabaseTableManager::RemoveAllStaff()
{
    for (unsigned int row = 0; row < CountPayloadRows(); ++row) {
        for (int kind = STAFF_TABLE_MANAGERS; kind <= STAFF_TABLE_TRAINERS; ++kind) {
            for (int i = 0, count = CountStaffPositions(kind); i < count; ++i)
                WritePayloadValueByRow(GetStaffField(GetStaffPosition(kind, i)), row, 0);
        }
    }
}

// Gives a person a job that is open, with the contract that was agreed on.
int cDatabaseTableManager::HireStaff(unsigned int staff, unsigned int organization, int position,
                                     const cStaffOffer* contract, const cStaffOffer* demand,
                                     const cStaffOffer* lowest)
{
    int field = GetStaffField(position);
    if (ReadPayloadReferenceByKey(field, organization))
        return HIRING_JOB_TAKEN;
    WritePayloadIntByKey(field, organization, staff);
    int salary = GetStaffSalarySteps(contract->mSalary);
    int kind = GetStaffKind(position);
    SetStaffSalarySteps(kind, staff, salary);
    SetStaffContractYears(kind, staff, contract->mYears);
    mOwnerFinances->UpdateMinorsPayroll();
    return HIRING_DONE;
}

// Gives a person who has a job a new contract for it.
int cDatabaseTableManager::ExtendStaffContract(unsigned int staff, int position, const cStaffOffer* contract,
                                               const cStaffOffer* demand, const cStaffOffer* lowest,
                                               unsigned int organization)
{
    if (ReadPayloadReferenceByKey(GetStaffField(position), organization) == staff) {
        int salary = GetStaffSalarySteps(contract->mSalary);
        int kind = GetStaffKind(position);
        SetStaffSalarySteps(kind, staff, salary);
        SetStaffContractYears(kind, staff, contract->mYears);
    }
    mOwnerFinances->UpdateMinorsPayroll();
    return HIRING_DONE;
}

// Fires a person from an organization. The job is open and the contract over.
void cDatabaseTableManager::ReleaseStaff(unsigned int staff, unsigned int organization)
{
    int isFound = 0;
    int field = NUM_ORG_ATTRIBS;
    eStaffPosition position;
    for (position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        field = GetStaffField(position);
        if (ReadPayloadReferenceByKey(field, organization) == staff) {
            isFound = 1;
            break;
        }
    }
    if (isFound) {
        WritePayloadIntByKey(field, organization, 0);
        SetStaffContractYears(GetStaffKind(position), staff, 0);
    }
    mOwnerFinances->UpdateMinorsPayroll();
}

// How good a team is at bat, on the mound, in the field and on the bases. The first three starters
// count four times, the other starters and the first closer three times, the other pitchers once. A
// hitter counts once and once more for each of the four lineups he is in; designated hitters add
// nothing in the field.
void cDatabaseTableManager::GetTeamStrengths(unsigned int teamID, float* hitting, float* pitching, float* fielding,
                                             float* speed) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    unsigned int count = rows->GetWordCount(teamID);
    float hittingTotal = 0.0f;
    float pitchingTotal = 0.0f;
    int fieldingTotal = 0;
    int speedTotal = 0;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = rows->GetWord(teamID, i);
        if (player == 0)
            continue;
        float overall = GetPlayerOverall(player, 0);
        float weight;
        if (IsPitcher(player)) {
            unsigned int place = FindDatabaseIndexedRowSequenceWord(rows->GetRow(teamID), player);
            if (place != -1)
                weight = place < NUM_TOP_STARTERS ? 4.0f : 3.0f;
            else
                weight = 1.0f;
            if (rows->CountRelievers(teamID, RELIEF_CLOSER)
                && rows->GetReliever(teamID, RELIEF_CLOSER, 0) == player)
                weight = 3.0f;
            pitchingTotal += overall * weight;
        } else {
            int ratings = ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT) * 2
                + ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT);
            ratings += ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_RIGHT) * 2
                + ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_LEFT);
            weight = rows->CountLineups(teamID, player) + 1.0f;
            hittingTotal += ratings * weight;
            speedTotal += int(ReadAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player) * weight);
            bool isDesignatedHitter = false;
            isDesignatedHitter |= rows->GetFielder(teamID, LINEUP_DH_VS_LEFT, POSITION_DESIGNATED_HITTER) == player;
            isDesignatedHitter |= rows->GetFielder(teamID, LINEUP_DH_VS_RIGHT, POSITION_DESIGNATED_HITTER) == player;
            if (isDesignatedHitter)
                weight = 0.0f;
            ratings = ReadAuxiliaryIntByKey(PLAYERATTRIB_FIELDING, player) * 2;
            ratings += ReadAuxiliaryIntByKey(PLAYERATTRIB_RANGE, player);
            ratings += ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWSTRENGTH, player);
            ratings += ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWACCURACY, player);
            fieldingTotal += int(ratings * weight);
        }
    }
    *hitting = hittingTotal;
    *pitching = pitchingTotal;
    *fielding = fieldingTotal;
    *speed = speedTotal;
}
