// ingameteam.cpp: a club during a game. It is copied from the database, plays the game, and keeps
// its statistics (ingameteam.h). The file name is ours. Built inside database_all.cpp. The
// functions run from 0x800962B4 to 0x8009DA60; neither end is marked by a file name in the binary.
#include "common/database/ingamedata/ingameteam.h"

#include "common/database/databasecolumns.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fesettings.h"

// Starts empty, with one injury allowed.
cInGameTeam::cInGameTeam()
    : mTeamInfo("", 0, 1), mTeamRecord("", 0, 1), mManager("", 0, 1), mInjuriesLeft(1)
{
    Reset();
}

// Copies the club from the database for the coming game: its players, pitchers and lineup. keep
// leaves the club as it is, for a second look at the same data, and rests nobody. A positive boost
// raises the players' ratings.
void cInGameTeam::Setup(const cTeamSetup* setup, int ratingsOnly, int keep, float boost)
{
    if (!keep)
        Reset();
    mRecord.SetKey(setup->mTeamID);
    LoadRoster();
    LoadPlayers(ratingsOnly);
    LoadPitchingStaff();
    LoadLineup(setup->mLineupType);
    if (!keep)
        RestPlayers(setup->mRestMode, setup->mSeasonPart);
    ApplyRatingBoost(boost);
}

// Adds a player to the club and to the end of the batting order.
inline void cInGameTeam::AddToLineup(int playerID)
{
    unsigned char rosterIndex = mRosterCount;
    mPlayers.mEntries[rosterIndex].mPlayerID = playerID;
    mLineup.mOrder.Append(rosterIndex);
    ++mRosterCount;
}

// Puts only the players of one saved lineup on the club, for a practice.
void cInGameTeam::SetupLineup(unsigned int teamID, unsigned int lineupType)
{
    Reset();
    mRecord.SetKey(teamID);
    cDatabaseTableManager* database = lbl_8061930C;
    mLineup.mType = lineupType;
    mLineup.mUnk24 = 1;
    unsigned int count = database->CountBatters(teamID, lineupType);
    for (unsigned int i = 0; i < count; ++i) {
        AddToLineup(database->GetBatter(teamID, lineupType, i));
    }
    LoadPlayers(0);
}

// Puts one hitter on the club, for a practice.
void cInGameTeam::SetupHitter(unsigned int teamID, int playerID)
{
    Reset();
    mRecord.SetKey(teamID);
    mLineup.mType = 4;
    mLineup.mUnk24 = 1;
    mPracticeHitterID = playerID;
    AddToLineup(playerID);
    LoadPlayers(0);
}

// Puts one pitcher on the club, for a practice; withCatcher adds a catcher.
void cInGameTeam::SetupPitcher(unsigned int teamID, int playerID, int withCatcher)
{
    Reset();
    mRecord.SetKey(teamID);
    mLineup.mType = 4;
    mLineup.mUnk24 = 2;
    unsigned char pitcher = mRosterCount;
    mPlayers.mEntries[pitcher].mPlayerID = playerID;
    mLineup.mPositions[0] = pitcher;
    ++mRosterCount;
    if (withCatcher == 1) {
        unsigned char catcher = mRosterCount;
        mPlayers.mEntries[catcher].mPlayerID = lbl_8061930C->GetFielder(teamID, LINEUP_VS_RIGHT, POSITION_CATCHER);
        mLineup.mPositions[1] = catcher;
        ++mRosterCount;
    }
    LoadPlayers(0);
}

// Sends the player to the mound.
void cInGameTeam::SetPitcher(int playerID)
{
    AssignPosition(FindRosterIndex(playerID, 1), POSITION_PITCHER);
}

// Trades two spots of the batting order.
void cInGameTeam::SwapLineupSpots(unsigned int first, unsigned int second)
{
    int player = mLineup.mOrder[first];
    mLineup.mOrder.Set(first, mLineup.mOrder[second]);
    mLineup.mOrder.Set(second, player);
}

// The player's roster index. For a player not on the club it is the first one with useFirst set, or
// NO_ROSTER_INDEX.
unsigned char cInGameTeam::FindRosterIndex(int playerID, int useFirst)
{
    unsigned char found = NO_ROSTER_INDEX;
    for (unsigned char i = 0; i < mRosterCount; ++i) {
        if (mPlayers.mEntries[i].mPlayerID == playerID) {
            found = i;
            break;
        }
    }
    if (found == NO_ROSTER_INDEX && useFirst == 1)
        found = 0;
    return found;
}

// The player's spot in the batting order, or NO_ROSTER_INDEX when he is not in it.
int cInGameTeam::FindLineupSpot(int rosterIndex)
{
    unsigned char found = NO_ROSTER_INDEX;
    for (unsigned char i = 0; i < mLineup.mOrder.GetCount(); ++i) {
        if (mLineup.mOrder[i] == rosterIndex) {
            found = i;
            break;
        }
    }
    return found;
}

// Finds what keeps the lineup from taking the field, as a LineupProblem, and stores the ID of the
// player at fault in playerID when it is not 0.
int cInGameTeam::GetLineupProblem(int designatedHitter, int* playerID)
{
    if (playerID)
        *playerID = 0;
    int last = designatedHitter ? POSITION_DESIGNATED_HITTER : POSITION_RIGHT_FIELD;
    for (PlayerPosition position = POSITION_PITCHER; position <= last; ++position) {
        int player = GetPlayerAtPosition(position);
        int status = GetPlayerStatus(FindRosterIndex(player, 1));
        if (status == ROSTER_EJECTED) {
            if (playerID)
                *playerID = player;
            return position == POSITION_PITCHER ? LINEUP_PITCHER_EJECTED : LINEUP_FIELDER_EJECTED;
        }
        if (status == ROSTER_INJURED) {
            if (playerID)
                *playerID = player;
            return position == POSITION_PITCHER ? LINEUP_PITCHER_INJURED : LINEUP_FIELDER_INJURED;
        }
    }
    int primary =
        mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, mLineup.mPositions[POSITION_PITCHER]);
    if (primary != POSITION_PITCHER && primary != POSITION_RELIEVER)
        return LINEUP_HITTER_PITCHING;
    return LINEUP_OK;
}

// Empties the club and its snapshot.
void cInGameTeam::Reset()
{
    for (int i = 0; i < MAX_ROSTER_PLAYERS; ++i)
        mSavedStamina[i] = 0;
    mSnapshot.mLineup.Reset();
    mSnapshot.mRecord.Reset();
    mStaff.mStarters.SetPosition(0);
    mStaff.mLongRelievers.SetPosition(0);
    mStaff.mMiddleRelievers.SetPosition(0);
    mStaff.mSetupMen.SetPosition(0);
    mStaff.mClosers.SetPosition(0);
    mRosterCount = 0;
    mLineup.Reset();
    mRecord.Reset();
    mPracticeHitterID = 0;
    mGameStakes = 0;
    mStreak = 0;
    for (int j = 0; j < MAX_ROSTER_PLAYERS; ++j) {
        mPlayers.mEntries[j].mPlayerID = 0;
        mPlayers.mEntries[j].mStatus = ROSTER_USED;
    }
    ResetGameData();
}

// Goes back to the club as it stood before the first pitch.
void cInGameTeam::RestoreSnapshot()
{
    ResetGameData();
    mLineup = mSnapshot.mLineup;
    mRecord.CopyFrom(mSnapshot.mRecord);
}

// Makes the player available for a new game and clears where he has played.
inline void cInGameRosterEntry::ResetGameData()
{
    mStatus = ROSTER_AVAILABLE;
    mGrandSlams = 0;
    mInsideTheParkHomeRuns = 0;
    mStealsOfHome = 0;
    mRunnersThrownOutAtHome = 0;
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position)
        mPositionsPlayed[position] = 0;
}

// Clears everything a game adds to the club and gives the pitchers their saved stamina back.
void cInGameTeam::ResetGameData()
{
    unsigned int row = 0;
    mBullpen.Reset();
    mPitchersUsedCount = 0;
    mInjuriesLeft = 1;
    for (int i = 0; i < MAX_PITCHERS_USED; ++i)
        mPitchersUsed[i].Reset();
    mBattersUsedCount = 0;
    for (int j = 0; j < MAX_ROSTER_PLAYERS; ++j)
        mBattersUsed[j].Reset();
    mLineup.mOrder.SetPosition(0);
    mRecord.ClearBytes();
    for (row = 0; row < MAX_ROSTER_PLAYERS; ++row) {
        mPlayers.mEntries[row].ResetGameData();
        mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_STAMINA, row, mSavedStamina[row]);
        mPlayers.mStats[STATS_THIS_GAME].mPitching.ClearRow(row);
        mPlayers.mStats[STATS_THIS_GAME].mBatting.ClearRow(row);
        mPlayers.mStats[STATS_THIS_GAME].mFielding.ClearRow(row);
        for (unsigned int split = 0; split < NUM_STAT_SPLITS; ++split) {
            mPlayers.mStats[STATS_THIS_GAME].mPitchingSplits[split]->ClearRow(row);
            mPlayers.mStats[STATS_THIS_GAME].mBattingSplits[split]->ClearRow(row);
        }
    }
    mUmpirePatience = 1.0f;
    mManagerEjected = 0;
    mArguedPitch = 0;
    mArguedInning = 0;
    mMoodBoost = 0;
    mAttributeModifier.Reset();
}

// Marks the starters as used and counts the game for them. In a full game of some types the other
// starting pitchers begin at half energy, so they cannot come in as fresh relievers.
void cInGameTeam::StartGame(int mode, unsigned int gameMode)
{
    if (mode == 0)
        ApplyOutOfPositionPenalties();
    int full = 0;
    if (gameMode == GAMEMODE_PLAYNOW || gameMode == GAMEMODE_EXHIBITION
        || gameMode == GAMEMODE_SCENARIOMODE || gameMode == GAMEMODE_NETWORKGAME)
        full = 1;
    int exhibition = mode == 0;
    int tired = 0;
    if (full == 1)
        tired = exhibition;
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        int rosterIndex = mLineup.mPositions[position];
        if (rosterIndex != NO_ROSTER_INDEX) {
            SetPlayerStatus(rosterIndex, ROSTER_USED);
            SetBattingStat(BATTING_GAMES, rosterIndex, 1, STATS_THIS_GAME);
        }
    }
    unsigned int count = mLineup.mOrder.GetCount();
    for (unsigned char spot = 0; spot < count; ++spot) {
        int rosterIndex = mLineup.mOrder[spot];
        if (rosterIndex != NO_ROSTER_INDEX) {
            SetPlayerStatus(rosterIndex, ROSTER_USED);
            SetBattingStat(BATTING_GAMES, rosterIndex, 1, STATS_THIS_GAME);
        }
    }
    int pitcher = GetPlayerAtPosition(POSITION_PITCHER);
    if (pitcher) {
        mPitchersUsed[mPitchersUsedCount].Reset();
        mPitchersUsed[mPitchersUsedCount].mPlayerID = pitcher;
        mPitchersUsed[mPitchersUsedCount].mFirstInning = 0;
        mPitchersUsed[mPitchersUsedCount].mRunnersOnBase = 0;
        ++mPitchersUsedCount;
    }
    if (tired == 1) {
        int current = mLineup.mPositions[POSITION_PITCHER];
        unsigned int starters = mStaff.mStarters.GetCount();
        for (unsigned char i = 0; i < starters; ++i) {
            int rosterIndex = mStaff.mStarters[i];
            if (rosterIndex != current)
                mPlayers.mPitcherRatings.WriteInt(
                    PITCHATTRIB_CURRENT_STAMINA_NL, rosterIndex,
                    mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_STAMINA, rosterIndex) >> 1);
        }
    } else if (mode == 6 && pitcher) {
        int rosterIndex = FindRosterIndex(pitcher, 1);
        mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_CURRENT_STAMINA_NL, rosterIndex,
                                          mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_STAMINA,
                                                                           rosterIndex));
    }
}

// A RosterStatus; an index with no player counts as used.
int cInGameTeam::GetPlayerStatus(unsigned int rosterIndex)
{
    int status = ROSTER_USED;
    if (rosterIndex != NO_ROSTER_INDEX && rosterIndex < mRosterCount)
        status = mPlayers.mEntries[rosterIndex].mStatus;
    return status;
}

// Records whether a player can still enter the game.
void cInGameTeam::SetPlayerStatus(unsigned int rosterIndex, int status)
{
    if (rosterIndex < mRosterCount)
        mPlayers.mEntries[rosterIndex].mStatus = status;
}

// The batting order spot offset places after the current one, or NO_ROSTER_INDEX without an order.
unsigned char cInGameTeam::GetUpcomingBatter(int offset)
{
    unsigned char spot = NO_ROSTER_INDEX;
    unsigned int count = mLineup.mOrder.GetCount();
    if (count)
        spot = ((unsigned char)mLineup.mOrder.GetPosition() + offset + count) % count;
    return spot;
}

// Whether the player at a roster index is a pitcher by trade.
int cInGameTeam::IsPitcher(unsigned char rosterIndex)
{
    int position = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, rosterIndex);
    return position == POSITION_PITCHER || position == POSITION_RELIEVER;
}

// The ID of the player at a position, or 0 when nobody plays there.
int cInGameTeam::GetPlayerAtPosition(PlayerPosition position)
{
    int rosterIndex = mLineup.mPositions[position];
    int playerID;
    if (rosterIndex == NO_ROSTER_INDEX)
        playerID = 0;
    else
        playerID = mPlayers.mEntries[rosterIndex].mPlayerID;
    return playerID;
}

// The position the player at a roster index is playing, or POSITION_NONE.
PlayerPosition cInGameTeam::FindPositionByRosterIndex(int rosterIndex)
{
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        if (rosterIndex == mLineup.mPositions[position])
            return position;
    }
    return POSITION_NONE;
}

// The position a player is playing, or POSITION_NONE.
PlayerPosition cInGameTeam::FindPositionByPlayer(int playerID)
{
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        if (playerID == GetPlayerAtPosition(position))
            return position;
    }
    return POSITION_NONE;
}

// The ID of the player at a spot of the batting order.
int cInGameTeam::GetBatter(unsigned char spot)
{
    return mPlayers.mEntries[mLineup.mOrder[spot]].mPlayerID;
}

// Whether the player is in the starting rotation.
int cInGameTeam::IsStarter(int playerID)
{
    int found = 0;
    for (unsigned int i = 0; i < mStaff.mStarters.GetCount(); ++i) {
        if (playerID == GetPlayerID(GetStarter(i))) {
            found = 1;
            break;
        }
    }
    return found;
}

// Whether the player is one of the long relievers.
int cInGameTeam::IsLongReliever(int playerID)
{
    int found = 0;
    for (unsigned int i = 0; i < mStaff.mLongRelievers.GetCount(); ++i) {
        if (playerID == GetPlayerID(GetLongReliever(i))) {
            found = 1;
            break;
        }
    }
    return found;
}

// Whether the player is one of the middle relievers.
int cInGameTeam::IsMiddleReliever(int playerID)
{
    int found = 0;
    for (unsigned int i = 0; i < mStaff.mMiddleRelievers.GetCount(); ++i) {
        if (playerID == GetPlayerID(GetMiddleReliever(i))) {
            found = 1;
            break;
        }
    }
    return found;
}

// Whether the player sets up the closer.
int cInGameTeam::IsSetupMan(int playerID)
{
    int found = 0;
    for (unsigned int i = 0; i < mStaff.mSetupMen.GetCount(); ++i) {
        if (playerID == GetPlayerID(GetSetupMan(i))) {
            found = 1;
            break;
        }
    }
    return found;
}

// Whether the player is the closer.
int cInGameTeam::IsCloser(int playerID)
{
    int found = 0;
    for (unsigned int i = 0; i < mStaff.mClosers.GetCount(); ++i) {
        if (playerID == GetPlayerID(GetCloser(i))) {
            found = 1;
            break;
        }
    }
    return found;
}

// Whether a player is a pitcher by trade.
int cInGameTeam::IsPlayerPitcher(int playerID)
{
    int rosterIndex = FindRosterIndex(playerID, 1);
    int position = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, rosterIndex);
    return position == POSITION_PITCHER || position == POSITION_RELIEVER;
}

// Stores one batting statistic.
void cInGameTeam::SetBattingStat(int field, unsigned int row, int value, int set)
{
    mPlayers.mStats[set].mBatting.WriteInt(field, row, value);
}

// Stores one pitching statistic.
void cInGameTeam::SetPitchingStat(int field, unsigned int row, int value, int set)
{
    mPlayers.mStats[set].mPitching.WriteInt(field, row, value);
}

// Stores one pitching statistic against batters of one hand.
void cInGameTeam::SetPitchingSplitStat(int field, unsigned int row, int split, int value, int set)
{
    mPlayers.mStats[set].mPitchingSplits[split]->WriteInt(field, row, value);
}

// Reads one batting statistic.
int cInGameTeam::GetBattingStat(int field, unsigned int row, int set)
{
    return mPlayers.mStats[set].mBatting.ReadInt(field, row);
}

// Reads one pitching statistic.
int cInGameTeam::GetPitchingStat(int field, unsigned int row, int set)
{
    return mPlayers.mStats[set].mPitching.ReadInt(field, row);
}

// A pitching average, as a PitchingAverage. The rates per inning are worked out from the totals;
// the others are stored.
float cInGameTeam::GetPitchingAverage(int field, unsigned int row, int set)
{
    switch (field) {
    case PITCHING_WALKS_HITS_PER_INNING: {
        float walks = GetPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS, set);
        float hits = GetPitchingSplitAverage(PITCHING_HITS, row, ALL_STAT_SPLITS, set);
        float innings = GetPitchingStat(PITCHING_INNINGS, row, set)
            + GetPitchingStat(PITCHING_OUTS, row, set) * (1.0f / 3.0f);
        float whip = 0.0f;
        if (innings > 0.0f)
            whip = (walks + hits) / innings;
        return whip;
    }
    case PITCHING_STRIKEOUTS_PER_NINE: {
        float strikeouts = GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS, set);
        float innings = GetPitchingStat(PITCHING_INNINGS, row, set)
            + GetPitchingStat(PITCHING_OUTS, row, set) * (1.0f / 3.0f);
        return innings != 0.0f ? strikeouts / (innings * (1.0f / 9.0f)) : 0.0f;
    }
    case PITCHING_WALKS_PER_NINE: {
        float walks = GetPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS, set);
        float innings = GetPitchingStat(PITCHING_INNINGS, row, set)
            + GetPitchingStat(PITCHING_OUTS, row, set) * (1.0f / 3.0f);
        return innings != 0.0f ? walks / (innings * (1.0f / 9.0f)) : 0.0f;
    }
    case PITCHING_HITS_PER_NINE: {
        float hits = GetPitchingSplitAverage(PITCHING_HITS, row, ALL_STAT_SPLITS, set);
        float innings = GetPitchingStat(PITCHING_INNINGS, row, set)
            + GetPitchingStat(PITCHING_OUTS, row, set) * (1.0f / 3.0f);
        return innings != 0.0f ? hits / (innings * (1.0f / 9.0f)) : 0.0f;
    }
    default:
        return mPlayers.mStats[set].mPitching.ReadFloat(field, row);
    }
}

// Reads one fielding statistic.
int cInGameTeam::GetFieldingStat(int field, unsigned int row, int set)
{
    return mPlayers.mStats[set].mFielding.ReadInt(field, row);
}

// Reads a pitching statistic against one hand or both.
int cInGameTeam::GetPitchingSplitStat(int field, unsigned int row, int split, int set)
{
    int value;
    if (split < ALL_STAT_SPLITS)
        value = mPlayers.mStats[set].mPitchingSplits[split]->ReadInt(field, row);
    else
        value = mPlayers.mStats[set].mPitchingSplits[1]->ReadInt(field, row)
            + mPlayers.mStats[set].mPitchingSplits[0]->ReadInt(field, row);
    return value;
}

// A pitching average against one hand, or against both, worked out again from their totals.
float cInGameTeam::GetPitchingSplitAverage(int field, unsigned int row, int split, int set)
{
    float value = 0.0f;
    if (split >= ALL_STAT_SPLITS) {
        switch (field) {
        case PITCHING_OPPONENT_AVERAGE: {
            float hits = GetPitchingSplitAverage(PITCHING_HITS, row, split, set);
            float atBats = GetPitchingSplitAverage(PITCHING_AT_BATS, row, split, set);
            value = 0.0f;
            if (atBats > 0.0f)
                value = hits / atBats;
            break;
        }
        case PITCHING_OPPONENT_ON_BASE: {
            float hits = GetPitchingSplitAverage(PITCHING_HITS, row, split, set);
            float walks = GetPitchingSplitStat(PITCHING_WALKS, row, split, set);
            float hitBatters = GetPitchingSplitStat(PITCHING_HIT_BATTERS, row, split, set);
            float sacrificeFlies = GetPitchingSplitStat(PITCHING_SACRIFICE_FLIES, row, split, set);
            float atBats = GetPitchingSplitAverage(PITCHING_AT_BATS, row, split, set);
            float appearances = atBats + walks + hitBatters + sacrificeFlies;
            value = 0.0f;
            if (appearances > 0.0f)
                value = (hits + walks + hitBatters) / appearances;
            break;
        }
        case PITCHING_OPPONENT_SLUGGING: {
            float totalBases = GetPitchingSplitAverage(PITCHING_TOTAL_BASES, row, split, set);
            float atBats = GetPitchingSplitAverage(PITCHING_AT_BATS, row, split, set);
            value = 0.0f;
            if (atBats >= 0.0f)
                value = totalBases / atBats;
            break;
        }
        case PITCHING_OPPONENT_ON_BASE_PLUS_SLUGGING: {
            float onBase = GetPitchingSplitAverage(PITCHING_OPPONENT_ON_BASE, row, split, set);
            float slugging = GetPitchingSplitAverage(PITCHING_OPPONENT_SLUGGING, row, split, set);
            value = onBase + slugging;
            break;
        }
        default:
            value = mPlayers.mStats[set].mPitchingSplits[1]->ReadFloat(field, row)
                + mPlayers.mStats[set].mPitchingSplits[0]->ReadFloat(field, row);
            break;
        }
    } else {
        value = mPlayers.mStats[set].mPitchingSplits[split]->ReadFloat(field, row);
    }
    return value;
}

// Reads a batting statistic against one hand or both.
int cInGameTeam::GetBattingSplitStat(int field, unsigned int row, int split, int set)
{
    int value;
    if (split < ALL_STAT_SPLITS)
        value = mPlayers.mStats[set].mBattingSplits[split]->ReadInt(field, row);
    else
        value = mPlayers.mStats[set].mBattingSplits[1]->ReadInt(field, row)
            + mPlayers.mStats[set].mBattingSplits[0]->ReadInt(field, row);
    return value;
}

// A batting average against one hand, or against both, worked out again from their totals.
float cInGameTeam::GetBattingSplitAverage(int field, unsigned int row, int split, int set)
{
    float value = 0.0f;
    if (split >= ALL_STAT_SPLITS) {
        switch (field) {
        case BATTING_AVERAGE: {
            float hits = GetBattingSplitAverage(BATTING_HITS, row, split, set);
            float atBats = GetBattingSplitAverage(BATTING_AT_BATS, row, split, set);
            value = 0.0f;
            if (atBats > 0.0f)
                value = hits / atBats;
            break;
        }
        case BATTING_ON_BASE: {
            float hits = GetBattingSplitAverage(BATTING_HITS, row, split, set);
            float walks = GetBattingSplitStat(BATTING_WALKS, row, split, set);
            float hitByPitches = GetBattingSplitStat(BATTING_HIT_BY_PITCH, row, split, set);
            float atBats = GetBattingSplitAverage(BATTING_AT_BATS, row, split, set);
            float sacrificeFlies = GetBattingSplitStat(BATTING_SACRIFICE_FLIES, row, split, set);
            float appearances = atBats + walks + hitByPitches + sacrificeFlies;
            value = 0.0f;
            if (appearances > 0.0f) {
                value = (hits + walks + hitByPitches) / appearances;
                RoundAverage(value);
            }
            break;
        }
        case BATTING_SLUGGING: {
            float totalBases = GetBattingSplitAverage(BATTING_TOTAL_BASES, row, split, set);
            float atBats = GetBattingSplitAverage(BATTING_AT_BATS, row, split, set);
            if (atBats > 0.0f) {
                value = totalBases / atBats;
                RoundAverage(value);
            }
            break;
        }
        case BATTING_ON_BASE_PLUS_SLUGGING: {
            float onBase = GetBattingSplitAverage(BATTING_ON_BASE, row, split, set);
            float slugging = GetBattingSplitAverage(BATTING_SLUGGING, row, split, set);
            value = onBase + slugging;
            break;
        }
        default:
            value = mPlayers.mStats[set].mBattingSplits[1]->ReadFloat(field, row)
                + mPlayers.mStats[set].mBattingSplits[0]->ReadFloat(field, row);
            break;
        }
    } else {
        value = mPlayers.mStats[set].mBattingSplits[split]->ReadFloat(field, row);
    }
    return value;
}

// The season's batting statistic with this game counted in.
int cInGameTeam::GetSeasonBattingStat(int field, unsigned int row)
{
    return GetBattingStat(field, row, STATS_THIS_GAME) + GetBattingStat(field, row, STATS_SEASON);
}

// The season's pitching statistic with this game counted in.
int cInGameTeam::GetSeasonPitchingStat(int field, unsigned int row)
{
    return GetPitchingStat(field, row, STATS_THIS_GAME) + GetPitchingStat(field, row, STATS_SEASON);
}

// The season's pitching average with this game counted in.
float cInGameTeam::GetSeasonPitchingAverage(int field, unsigned int row)
{
    float value = 0.0f;
    switch (field) {
    case PITCHING_EARNED_RUN_AVERAGE: {
        float earnedRuns = GetSeasonPitchingStat(PITCHING_EARNED_RUNS, row);
        float innings = GetSeasonPitchingStat(PITCHING_INNINGS, row)
            + GetSeasonPitchingStat(PITCHING_OUTS, row) * (1.0f / 3.0f);
        value = 0.0f;
        if (innings > 0.0f)
            value = earnedRuns * 9.0f / innings;
        break;
    }
    case 2:
        value = GetPitchingAverage(2, row, STATS_SEASON);
        break;
    case PITCHING_WALKS_HITS_PER_INNING: {
        float walks = GetSeasonPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS);
        float hits = GetSeasonPitchingSplitAverage(PITCHING_HITS, row, ALL_STAT_SPLITS);
        float innings = GetSeasonPitchingStat(PITCHING_INNINGS, row)
            + GetSeasonPitchingStat(PITCHING_OUTS, row) * (1.0f / 3.0f);
        value = 0.0f;
        if (innings > 0.0f)
            value = (walks + hits) / innings;
        break;
    }
    case PITCHING_STRIKEOUTS_PER_NINE: {
        float strikeouts = GetSeasonPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS);
        float innings = GetSeasonPitchingStat(PITCHING_INNINGS, row)
            + GetSeasonPitchingStat(PITCHING_OUTS, row) * (1.0f / 3.0f);
        value = 0.0f;
        if (innings > 0.0f)
            value = strikeouts / (innings * (1.0f / 9.0f));
        break;
    }
    case PITCHING_WALKS_PER_NINE: {
        float walks = GetSeasonPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS);
        float innings = GetSeasonPitchingStat(PITCHING_INNINGS, row)
            + GetSeasonPitchingStat(PITCHING_OUTS, row) * (1.0f / 3.0f);
        value = 0.0f;
        if (innings > 0.0f)
            value = walks / (innings * (1.0f / 9.0f));
        break;
    }
    case PITCHING_HITS_PER_NINE: {
        float hits = GetSeasonPitchingSplitAverage(PITCHING_HITS, row, ALL_STAT_SPLITS);
        float innings = GetSeasonPitchingStat(PITCHING_INNINGS, row)
            + GetSeasonPitchingStat(PITCHING_OUTS, row) * (1.0f / 3.0f);
        value = 0.0f;
        if (innings > 0.0f)
            value = hits / (innings * (1.0f / 9.0f));
        break;
    }
    case 4:
        value = GetPitchingAverage(4, row, STATS_SEASON);
        break;
    default:
        value = GetPitchingAverage(field, row, STATS_THIS_GAME)
            + GetPitchingAverage(field, row, STATS_SEASON);
        break;
    }
    return value;
}

// The season's fielding statistic with this game counted in.
int cInGameTeam::GetSeasonFieldingStat(int field, unsigned int row)
{
    return GetFieldingStat(field, row, STATS_THIS_GAME) + GetFieldingStat(field, row, STATS_SEASON);
}

// The season's pitching statistic against one hand or both, with this game counted in.
int cInGameTeam::GetSeasonPitchingSplitStat(int field, unsigned int row, int split)
{
    return GetPitchingSplitStat(field, row, split, STATS_THIS_GAME)
        + GetPitchingSplitStat(field, row, split, STATS_SEASON);
}

// The season's pitching average against one hand or both, with this game counted in.
float cInGameTeam::GetSeasonPitchingSplitAverage(int field, unsigned int row, int split)
{
    float value = 0.0f;
    switch (field) {
    case PITCHING_OPPONENT_AVERAGE: {
        float hits = GetSeasonPitchingSplitAverage(PITCHING_HITS, row, split);
        float atBats = GetSeasonPitchingSplitAverage(PITCHING_AT_BATS, row, split);
        value = hits / atBats;
        break;
    }
    case PITCHING_OPPONENT_ON_BASE: {
        float hits = GetSeasonPitchingSplitAverage(PITCHING_HITS, row, split);
        float walks = GetSeasonPitchingSplitStat(PITCHING_WALKS, row, split);
        float hitBatters = GetSeasonPitchingSplitStat(PITCHING_HIT_BATTERS, row, split);
        float sacrificeFlies = GetSeasonPitchingSplitStat(PITCHING_SACRIFICE_FLIES, row, split);
        float atBats = GetSeasonPitchingSplitAverage(PITCHING_AT_BATS, row, split);
        float appearances = atBats + walks + hitBatters + sacrificeFlies;
        value = 0.0f;
        if (appearances > 0.0f)
            value = (hits + walks + hitBatters) / appearances;
        break;
    }
    case PITCHING_OPPONENT_SLUGGING: {
        float totalBases = GetSeasonPitchingSplitAverage(PITCHING_TOTAL_BASES, row, split);
        float atBats = GetSeasonPitchingSplitAverage(PITCHING_AT_BATS, row, split);
        value = 0.0f;
        if (atBats > 0.0f)
            value = totalBases / atBats;
        break;
    }
    case PITCHING_OPPONENT_ON_BASE_PLUS_SLUGGING: {
        float onBase = GetSeasonPitchingSplitAverage(PITCHING_OPPONENT_ON_BASE, row, split);
        float slugging = GetSeasonPitchingSplitAverage(PITCHING_OPPONENT_SLUGGING, row, split);
        value = onBase + slugging;
        break;
    }
    default:
        value = GetPitchingSplitAverage(field, row, split, STATS_THIS_GAME)
            + GetPitchingSplitAverage(field, row, split, STATS_SEASON);
        break;
    }
    return value;
}

// The season's batting statistic against one hand or both, with this game counted in.
int cInGameTeam::GetSeasonBattingSplitStat(int field, unsigned int row, int split)
{
    return GetBattingSplitStat(field, row, split, STATS_THIS_GAME)
        + GetBattingSplitStat(field, row, split, STATS_SEASON);
}

// The season's batting average against one hand or both, with this game counted in.
float cInGameTeam::GetSeasonBattingSplitAverage(int field, unsigned int row, int split)
{
    float value = 0.0f;
    switch (field) {
    case BATTING_AVERAGE: {
        float hits = GetSeasonBattingSplitAverage(BATTING_HITS, row, split);
        float atBats = GetSeasonBattingSplitAverage(BATTING_AT_BATS, row, split);
        if (atBats > 0.0f)
            value = hits / atBats;
        break;
    }
    case BATTING_ON_BASE: {
        float hits = GetSeasonBattingSplitAverage(BATTING_HITS, row, split);
        float walks = GetSeasonBattingSplitStat(BATTING_WALKS, row, split);
        float hitByPitches = GetSeasonBattingSplitStat(BATTING_HIT_BY_PITCH, row, split);
        float atBats = GetSeasonBattingSplitAverage(BATTING_AT_BATS, row, split);
        float sacrificeFlies = GetSeasonBattingSplitStat(BATTING_SACRIFICE_FLIES, row, split);
        float appearances = atBats + walks + hitByPitches + sacrificeFlies;
        value = 0.0f;
        if (appearances > 0.0f) {
            value = (hits + walks + hitByPitches) / appearances;
            RoundAverage(value);
        }
        break;
    }
    case BATTING_SLUGGING: {
        float totalBases = GetSeasonBattingSplitAverage(BATTING_TOTAL_BASES, row, split);
        float atBats = GetSeasonBattingSplitAverage(BATTING_AT_BATS, row, split);
        value = 0.0f;
        if (atBats > 0.0f) {
            value = totalBases / atBats;
            RoundAverage(value);
        }
        break;
    }
    case BATTING_ON_BASE_PLUS_SLUGGING: {
        float onBase = GetSeasonBattingSplitAverage(BATTING_ON_BASE, row, split);
        float slugging = GetSeasonBattingSplitAverage(BATTING_SLUGGING, row, split);
        value = onBase + slugging;
        break;
    }
    default:
        value = GetBattingSplitAverage(field, row, split, STATS_THIS_GAME)
            + GetBattingSplitAverage(field, row, split, STATS_SEASON);
        break;
    }
    return value;
}

// A career batting total with this game counted in. Career columns: games, at-bats, hits, and four
// more totals.
int cInGameTeam::GetCareerBattingStat(int field, unsigned int row)
{
    int career = mPlayers.mCareerBatting.ReadInt(field, row);
    int game = 0;
    switch (field) {
    case 0:
        game = GetBattingStat(BATTING_GAMES, row, STATS_THIS_GAME);
        break;
    case 1:
        game = int(GetBattingSplitAverage(BATTING_AT_BATS, row, ALL_STAT_SPLITS, STATS_THIS_GAME));
        break;
    case 2:
        game = int(GetBattingSplitAverage(BATTING_HITS, row, ALL_STAT_SPLITS, STATS_THIS_GAME));
        break;
    case 3:
        game = GetBattingSplitStat(0, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
        break;
    case 4:
        game = GetBattingSplitStat(1, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
        break;
    case 5:
        game = GetBattingStat(3, row, STATS_THIS_GAME);
        break;
    case 6:
        game = GetBattingStat(1, row, STATS_THIS_GAME);
        break;
    }
    return career + game;
}

// The career batting average with this game counted in; field 0 is the only one.
float cInGameTeam::GetCareerBattingAverage(int field, unsigned int row)
{
    float value = 0.0f;
    if (field == 0) {
        float hits = GetCareerBattingStat(2, row);
        float atBats = GetCareerBattingStat(1, row);
        if (atBats > 0.0f)
            value = hits / atBats;
    }
    return value;
}

// A career pitching total with this game counted in. Career columns 1, 5, 6, 7 and 8 are earned
// runs, walks, strikeouts, innings and outs.
int cInGameTeam::GetCareerPitchingStat(int field, unsigned int row)
{
    int career = mPlayers.mCareerPitching.ReadInt(field, row);
    int game = 0;
    switch (field) {
    case 0:
        game = GetPitchingStat(PITCHING_GAMES, row, STATS_THIS_GAME);
        break;
    case 7:
        game = GetPitchingStat(PITCHING_INNINGS, row, STATS_THIS_GAME);
        break;
    case 8:
        game = GetPitchingStat(PITCHING_OUTS, row, STATS_THIS_GAME);
        break;
    case 1:
        game = GetPitchingStat(PITCHING_EARNED_RUNS, row, STATS_THIS_GAME);
        break;
    case 3:
        game = GetPitchingStat(3, row, STATS_THIS_GAME);
        break;
    case 2:
        game = GetPitchingStat(4, row, STATS_THIS_GAME);
        break;
    case 4:
        game = GetPitchingStat(7, row, STATS_THIS_GAME);
        break;
    case 6:
        game = GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
        break;
    case 5:
        game = GetPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
        break;
    }
    return career + game;
}

// The career earned run average with this game counted in; field 0 is the only one.
float cInGameTeam::GetCareerPitchingAverage(int field, unsigned int row)
{
    float value = 0.0f;
    if (field == 0) {
        float earnedRuns = GetCareerPitchingStat(1, row);
        float innings = GetCareerPitchingStat(7, row)
            + GetCareerPitchingStat(8, row) * (1.0f / 3.0f);
        if (innings > 0.0f)
            value = earnedRuns * 9.0f / innings;
    }
    return value;
}

// Credits the pitcher with an out; three make an inning.
void cInGameTeam::AddPitcherOut(unsigned int row)
{
    unsigned int outs = GetPitchingStat(PITCHING_OUTS, row, STATS_THIS_GAME);
    int innings = GetPitchingStat(PITCHING_INNINGS, row, STATS_THIS_GAME);
    if (++outs > 2) {
        outs = 0;
        ++innings;
    }
    SetPitchingStat(PITCHING_OUTS, row, outs, STATS_THIS_GAME);
    SetPitchingStat(PITCHING_INNINGS, row, innings, STATS_THIS_GAME);
}

// A rating that depends on the opponent's hand, or the sum of both.
int cInGameTeam::GetHandRating(int field, unsigned int row, int split)
{
    int value;
    if (split < ALL_STAT_SPLITS)
        value = mPlayers.mHandRatings[split]->ReadInt(field, row);
    else
        value = mPlayers.mHandRatings[1]->ReadInt(field, row)
            + mPlayers.mHandRatings[0]->ReadInt(field, row);
    return value;
}

// Whether the club can still replace both a hitter and a pitcher.
int cInGameTeam::HasBenchAndBullpen()
{
    return HasBenchPlayer() == 1 && HasReliever() == 1;
}

// Whether a player who is not a pitcher can still enter the game.
int cInGameTeam::HasBenchPlayer()
{
    int available = 0;
    unsigned int count = mRosterCount;
    for (unsigned char i = 0; i < count; ++i) {
        if (GetPlayerStatus(i) == ROSTER_AVAILABLE) {
            int position = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, i);
            if (position != POSITION_PITCHER && position != POSITION_RELIEVER)
                ++available;
        }
    }
    return available > 0;
}

// Whether any pitcher, starters included, can still enter the game.
int cInGameTeam::HasReliever()
{
    if (HasBullpenReliever() == 1)
        return 1;
    return HasAvailablePitcher(mStaff.mStarters) == 1;
}

// Whether a reliever can still enter the game.
int cInGameTeam::HasBullpenReliever()
{
    if (HasAvailablePitcher(mStaff.mLongRelievers) == 1)
        return 1;
    if (HasAvailablePitcher(mStaff.mMiddleRelievers) == 1)
        return 1;
    if (HasAvailablePitcher(mStaff.mSetupMen) == 1)
        return 1;
    return HasAvailablePitcher(mStaff.mClosers) == 1;
}

// Whether one of these pitchers can still enter the game.
int cInGameTeam::HasAvailablePitcher(const cPickListBase<unsigned char>& pitchers)
{
    for (unsigned int i = 0; i < pitchers.GetCount(); ++i) {
        if (GetPlayerStatus(pitchers[i]) == ROSTER_AVAILABLE)
            return 1;
    }
    return 0;
}

// Brings in a pitcher: closes the outgoing pitcher's line, opens the new one's and takes him off
// the bullpen mounds.
void cInGameTeam::ChangePitcher(int playerID, int runs, int opponentRuns, int inning,
                                int runnersOnBase)
{
    unsigned char rosterIndex = FindRosterIndex(playerID, 1);
    if (rosterIndex != NO_ROSTER_INDEX) {
        int position = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, rosterIndex);
        if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
            mPitchersUsed[mPitchersUsedCount - 1].mLead = runs - opponentRuns;
            mPitchersUsed[mPitchersUsedCount - 1].mLastInning = inning;
            mPitchersUsed[mPitchersUsedCount].Reset();
            mPitchersUsed[mPitchersUsedCount].mPlayerID = playerID;
            mPitchersUsed[mPitchersUsedCount].mFirstInning = inning;
            mPitchersUsed[mPitchersUsedCount].mRunnersOnBase = runnersOnBase;
            ++mPitchersUsedCount;
        }
        Substitute(rosterIndex, POSITION_PITCHER);
    }
    for (int i = 0; i < mBullpen.mPitchers.GetCount(); ++i) {
        if (GetBullpenPlayer(i) == playerID)
            mBullpen.mPitchers.RemoveAt((unsigned char)i);
    }
}

// Puts a player into the game at a position. A club with no one left to bring in can lose nobody
// else to injury.
void cInGameTeam::Substitute(unsigned char rosterIndex, int position)
{
    if (mLineup.mPositions[position] != rosterIndex) {
        AssignPosition(rosterIndex, position);
        mPlayers.mEntries[rosterIndex].mStatus = ROSTER_USED;
        mPlayers.mStats[STATS_THIS_GAME].mFielding.WriteInt(0, rosterIndex, 1);
    }
    if (!HasBenchAndBullpen())
        mInjuriesLeft = 0;
}

// Puts a player at a position and in the batting order spot of the player he replaces.
void cInGameTeam::AssignPosition(unsigned char rosterIndex, int position)
{
    unsigned int count = mLineup.mOrder.GetCount();
    for (unsigned int spot = 0; spot < count; ++spot) {
        if (mLineup.mOrder[spot] == mLineup.mPositions[position]) {
            mLineup.mOrder.Set(spot, rosterIndex);
            break;
        }
    }
    mLineup.mPositions[position] = rosterIndex;
}

// Starts a player warming up.
void cInGameTeam::AddBullpenPlayer(int playerID)
{
    for (unsigned int i = 0; i < MAX_ROSTER_PLAYERS; ++i) {
        if (mPlayers.mEntries[i].mPlayerID == playerID) {
            AddBullpenPitcher((unsigned char)i);
            return;
        }
    }
}

// Starts the player at a roster index warming up, unless he already is.
void cInGameTeam::AddBullpenPitcher(unsigned char rosterIndex)
{
    int count = mBullpen.mPitchers.GetCount();
    if (count > 0 && mBullpen.mPitchers[0] == rosterIndex)
        return;
    if (count > 1 && mBullpen.mPitchers[1] == rosterIndex)
        return;
    mBullpen.mPitchers.Append(rosterIndex);
}

// The ID of a pitcher warming up, or 0.
int cInGameTeam::GetBullpenPlayer(int index)
{
    int playerID = 0;
    unsigned int rosterIndex = mBullpen.mPitchers[(unsigned char)index];
    if (rosterIndex < MAX_ROSTER_PLAYERS)
        playerID = mPlayers.mEntries[rosterIndex].mPlayerID;
    return playerID;
}

// The share of his stamina the pitcher on the mound has left.
float cInGameTeam::GetPitcherEnergy()
{
    unsigned char rosterIndex = mLineup.mPositions[POSITION_PITCHER];
    float maximum = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_STAMINA, rosterIndex);
    float energy = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_CURRENT_STAMINA_NL, rosterIndex);
    float ratio = maximum > 0.0f ? energy / maximum : 0.0f;
    return ratio;
}

// Copies every player's ratings and, unless ratingsOnly is set, his statistics for the season, last
// season and his career, along with the rows of the club and its manager.
void cInGameTeam::LoadPlayers(int ratingsOnly)
{
    char text[256];
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseRecordBuffer& record = mRecord;
    int level = record.mLevel;
    unsigned int teamID = record.mKey;
    int statLevel = GetLevelStatSet(level, 1);
    unsigned int row = 0;
    if (!ratingsOnly) {
        for (row = 0; row < 4; ++row) {
            database->ReadLookupTextByKey(row, teamID, text);
            mTeamInfo.WriteText(row, 0, text, 0);
        }
        for (row = 0; row < 56; ++row)
            mTeamInfo.WriteInt(row, 0, database->ReadLookupIntByKey(row, teamID));
        for (row = 0; row < 4; ++row)
            mTeamRecord.WriteInt(row, 0, database->ReadLookupPairIntByKey(row, teamID, 1));
        int reference = level == kTeamLevelMajor ? ORG_MLB_MANAGER : ORG_MINORS_MANAGER;
        record.mManagerID =
            database->ReadPayloadReferenceByKey(reference, database->GetOrganization(teamID));
        for (row = 0; row < 2; ++row) {
            database->ReadTable0TextByKey(row, record.mManagerID, text);
            mManager.WriteText(row, 0, text, 0);
        }
        for (row = 0; row < 22; ++row)
            mManager.WriteInt(row, 0, database->ReadTable0IntByKey(row, record.mManagerID));
    }
    mPlayers.mStats[STATS_THIS_GAME].mBatting.ClearRows();
    mPlayers.mStats[STATS_THIS_GAME].mPitching.ClearRows();
    mPlayers.mStats[STATS_THIS_GAME].mFielding.ClearRows();
    mPlayers.mStats[STATS_THIS_GAME].mBattingSplits[1]->ClearRows();
    mPlayers.mStats[STATS_THIS_GAME].mBattingSplits[0]->ClearRows();
    mPlayers.mStats[STATS_THIS_GAME].mPitchingSplits[1]->ClearRows();
    mPlayers.mStats[STATS_THIS_GAME].mPitchingSplits[0]->ClearRows();
    mPlayers.mCareerBatting.ClearRows();
    mPlayers.mCareerPitching.ClearRows();
    database->mIsCopyingPlayers = 1;
    unsigned int count = mRosterCount;
    for (row = 0; row < count; ++row) {
        int player = database->GetPlayerRow(mPlayers.mEntries[row].mPlayerID);
        int pitcher = database->GetPitcherRow(mPlayers.mEntries[row].mPlayerID);
        unsigned int i;
        unsigned int j;
        int value;
        if (!ratingsOnly) {
            for (i = 0; i < 7; ++i)
                mPlayers.mCareerBatting.WriteInt(i, row,
                                                 database->ReadAuxiliaryTailIntByRow(i, player));
            for (i = 0; i < 9; ++i) {
                value = pitcher != -1 ? database->ReadExtendedTailIntByRow(i, pitcher) : 0;
                mPlayers.mCareerPitching.WriteInt(i, row, value);
            }
            for (i = 0; i < 4; ++i) {
                if (statLevel == 1)
                    mPlayers.mStats[STATS_LAST_SEASON].mBatting.WriteInt(
                        i, row, database->GetBattingStatByRow(i, player, STATS_LAST_YEAR));
                mPlayers.mStats[STATS_SEASON].mBatting.WriteInt(
                    i, row, database->GetBattingStatByRow(i, player, statLevel));
            }
            for (i = 0; i < 14; ++i) {
                value = 0;
                if (statLevel == 1) {
                    if (pitcher != -1)
                        value = database->GetPitchingStatByRow(i, pitcher, STATS_LAST_YEAR);
                    mPlayers.mStats[STATS_LAST_SEASON].mPitching.WriteInt(i, row, value);
                }
                value = pitcher != -1 ? database->GetPitchingStatByRow(i, pitcher, statLevel) : 0;
                mPlayers.mStats[STATS_SEASON].mPitching.WriteInt(i, row, value);
            }
            for (i = 0; i < 3; ++i) {
                if (statLevel == 1)
                    mPlayers.mStats[STATS_LAST_SEASON].mFielding.WriteInt(
                        i, row, database->ReadAuxiliarySlotIntByRow(i, player, 0));
                mPlayers.mStats[STATS_SEASON].mFielding.WriteInt(
                    i, row, database->ReadAuxiliarySlotIntByRow(i, player, statLevel));
            }
            for (i = 0; i < 12; ++i) {
                for (j = 0; j < NUM_STAT_SPLITS; ++j) {
                    if (statLevel == 1) {
                        value = database->GetBattingSplitStatByRow(i, player, STATS_LAST_YEAR, j);
                        mPlayers.mStats[STATS_LAST_SEASON].mBattingSplits[j]->WriteInt(i, row,
                                                                                       value);
                    }
                    value = database->GetBattingSplitStatByRow(i, player, statLevel, j);
                    mPlayers.mStats[STATS_SEASON].mBattingSplits[j]->WriteInt(i, row, value);
                }
            }
            for (i = 0; i < 11; ++i) {
                for (j = 0; j < NUM_STAT_SPLITS; ++j) {
                    if (statLevel == 1) {
                        // EA's slip: this year's numbers go into last season's set. The other statistics
                        // above take last year's.
                        value = pitcher != -1 ? database->GetPitchingSplitStatByRow(i, pitcher, STATS_THIS_YEAR, j) : 0;
                        mPlayers.mStats[STATS_LAST_SEASON].mPitchingSplits[j]->WriteInt(i, row,
                                                                                        value);
                    }
                    value = pitcher != -1 ? database->GetPitchingSplitStatByRow(i, pitcher, statLevel, j) : 0;
                    mPlayers.mStats[STATS_SEASON].mPitchingSplits[j]->WriteInt(i, row, value);
                }
            }
        }
        for (i = 0; i < 2; ++i) {
            for (j = 0; j < 27; ++j) {
                value = database->GetTiredHandRatingByRow(j, player,
                                    database->ReadAuxiliarySecondaryIntByRow(j, player, i));
                mPlayers.mHandRatings[i]->WriteInt(j, row, value);
            }
        }
        for (i = 0; i < 55; ++i)
            mPlayers.mPlayerRatings.WriteInt(
                i, row,
                database->GetTiredRatingByRow(i, player, database->ReadAuxiliaryIntByRow(i, player)));
        for (i = 0; i < 2; ++i) {
            database->ReadAuxiliaryTextByRow(i, player, text);
            mPlayers.mPlayerRatings.WriteText(i, row, text, 0);
        }
        for (i = 0; i < 28; ++i) {
            value = pitcher != -1 ? database->ReadExtendedIntByRow(i, pitcher) : 0;
            mPlayers.mPitcherRatings.WriteInt(i, row, value);
        }
    }
    database->mIsCopyingPlayers = 0;
}

// In the regular season, notes whether the club is first or last in its division. A major-league
// club also gets its players' places among the league's leaders.
void cInGameTeam::LoadStandings()
{
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseRecordBuffer& record = mRecord;
    int teamID = record.mKey;
    int level = record.mLevel;
    if (cFESettings::Get()->IsFranchise() == 1 && cSeason::Get()->IsRegularSeason() == 1) {
        cDivisionStandings& standings = GetDivisionStandings(database->ReadLookupIntByKey(1, teamID), 0);
        int last = standings.GetCount() - 1;
        record.mInFirstPlace = teamID == standings[0].mTeam;
        record.mInLastPlace = teamID == standings[last].mTeam;
        // The runner-up's line is read and not used.
        if (record.mInFirstPlace == 1) {
            cDivisionStanding second = standings[1];
        }
        record.mUnknown18 = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, teamID, 1));
    }
    if (level == 0)
        LoadLeagueRanks();
}

// Copies the first count entries of a sorted list and returns the list to its start.
void cInGameTeam::GetLeaders(cPickListBase<int>& list, int* leaders, int count)
{
    int remaining = list.GetCount();
    if (remaining > count)
        remaining = count;
    list.First();
    for (int i = 0; i < remaining; ++i) {
        leaders[i] = list.Get();
        list.Step();
    }
    list.Rewind();
}

// Notes the player's place among the leaders in a batting category, or -1.
void cInGameTeam::SetBattingRank(int count, const int* leaders, unsigned char rosterIndex,
                                 int field, int level)
{
    signed char rank = -1;
    for (signed char i = 0; i < count; ++i) {
        if (mPlayers.mEntries[rosterIndex].mPlayerID == leaders[i]) {
            rank = i;
            break;
        }
    }
    if (cFESettings::Get()->IsFranchise() && level == 1)
        mPlayers.mEntries[rosterIndex].mSeasonBattingRanks[field] = rank;
    else if (!cFESettings::Get()->IsFranchise() || level == 0)
        mPlayers.mEntries[rosterIndex].mBattingRanks[field] = rank;
}

// Notes the player's place among the leaders in a pitching category, or -1.
void cInGameTeam::SetPitchingRank(int count, const int* leaders, unsigned char rosterIndex,
                                  int field, int level)
{
    signed char rank = -1;
    for (unsigned char i = 0; i < count; ++i) {
        if (mPlayers.mEntries[rosterIndex].mPlayerID == leaders[i]) {
            rank = i;
            break;
        }
    }
    if (cFESettings::Get()->IsFranchise() && level == 1)
        mPlayers.mEntries[rosterIndex].mSeasonPitchingRanks[field] = rank;
    else if (!cFESettings::Get()->IsFranchise() || level == 0)
        mPlayers.mEntries[rosterIndex].mPitchingRanks[field] = rank;
}

// Ranks the club's players against the league, by the season's statistics and, in the dynasty and
// owner modes, by last season's too.
void cInGameTeam::LoadLeagueRanks()
{
    int teamIDs[MAX_LEAGUE_TEAMS];
    cTeamList<40> teams;
    int level = mRecord.mLevel;
    ListTeams(&teams, GetLevelTeams(level));
    int count = teams.GetCount();
    for (int i = 0; i < count; ++i) {
        teamIDs[i] = teams.Get();
        teams.Step();
    }
    teams.Rewind();
    LoadLevelRanks(GetLevelStatSet(level, 1), teamIDs, count);
    if (cFESettings::Get()->IsFranchise() == 1)
        LoadLevelRanks(GetLevelStatSet(level, 0), teamIDs, count);
}

// Ranks the club's players against the teams' in fourteen categories.
void cInGameTeam::LoadLevelRanks(int level, const int* teams, int teamCount)
{
    cPlayerList<MAX_LEAGUE_PLAYERS> players;
    int leaders[NUM_LEADERS];
    float values[MAX_LEAGUE_PLAYERS];
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int count = database->CountTeamPlayers(mRecord.mKey);
    unsigned char row;
    SortByBattingSplit(database, players, values, teams, teamCount, 1, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 0, level);
    SortByBattingTotal(database, players, values, teams, teamCount, 3, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 1, level);
    SortByBattingAverage(database, players, values, teams, teamCount, 0, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 3, level);
    SortByBattingTotal(database, players, values, teams, teamCount, 1, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 2, level);
    SortByBattingSplit(database, players, values, teams, teamCount, 3, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 4, level);
    SortByBattingSplit(database, players, values, teams, teamCount, 4, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 5, level);
    if (cFESettings::Get()->IsFranchise())
        SortByBattingAverage(database, players, values, teams, teamCount, 2, level, IsRegularHitter, 1);
    else
        SortByBattingAverage(database, players, values, teams, teamCount, 2, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 6, level);
    SortByBattingSplit(database, players, values, teams, teamCount, 0, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetBattingRank(NUM_LEADERS, leaders, row, 7, level);
    SortByPitchingTotal(database, players, values, teams, teamCount, 3, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetPitchingRank(NUM_LEADERS, leaders, row, 1, level);
    SortByPitchingTotal(database, players, values, teams, teamCount, 4, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetPitchingRank(NUM_LEADERS, leaders, row, 2, level);
    SortByPitchingTotal(database, players, values, teams, teamCount, 7, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetPitchingRank(NUM_LEADERS, leaders, row, 0, level);
    SortByPitchingSplit(database, players, values, teams, teamCount, 2, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetPitchingRank(NUM_LEADERS, leaders, row, 4, level);
    SortByPitchingSplit(database, players, values, teams, teamCount, 0, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetPitchingRank(NUM_LEADERS, leaders, row, 3, level);
    SortByPitchingTotal(database, players, values, teams, teamCount, 1, level, 0, 1);
    GetLeaders(players, leaders, NUM_LEADERS);
    for (row = 0; row < count; ++row)
        SetPitchingRank(NUM_LEADERS, leaders, row, 5, level);
}

// Lowers the three fielding ratings of a player away from his own position: by 1 at his second
// position, by 5 anywhere else.
void cInGameTeam::ApplyOutOfPositionPenalties()
{
    for (PlayerPosition position = POSITION_CATCHER; position <= POSITION_RIGHT_FIELD; ++position) {
        unsigned char rosterIndex = mLineup.mPositions[position];
        int primary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, rosterIndex);
        int secondary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SECONDARY_POSITION, rosterIndex);
        int playsPrimary = CanPlayPosition(position, primary);
        int playsSecondary = CanPlayPosition(position, secondary);
        if (!playsPrimary) {
            int penalty = 1;
            if (!playsSecondary)
                penalty = 5;
            mPlayers.mPlayerRatings.WriteInt(
                PLAYERATTRIB_THROWACCURACY, rosterIndex,
                Clamp(mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_THROWACCURACY, rosterIndex)
                          - penalty,
                      0, 15));
            mPlayers.mPlayerRatings.WriteInt(
                PLAYERATTRIB_FIELDING, rosterIndex,
                Clamp(mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_FIELDING, rosterIndex)
                          - penalty,
                      0, 15));
            mPlayers.mPlayerRatings.WriteInt(
                PLAYERATTRIB_THROWSTRENGTH, rosterIndex,
                Clamp(mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_THROWSTRENGTH, rosterIndex)
                          - penalty,
                      0, 15));
        }
    }
}

// Raises or lowers the pitches of the pitchers and two of every player's hand ratings by up to a
// share of themselves. It does nothing in a spring training game or when the setting is off.
void cInGameTeam::ApplyRatingBoost(float boost)
{
    if (cFESettings::Get()->IsFranchise() && cSeason::Get()->IsSpringTraining())
        return;
    if (!lbl_8061930C->GetSavedGameOptions()->mUseRatingBoost)
        return;
    float scale = boost * 0.1f;
    scale = scale * 0.7f;
    for (unsigned int row = 0; row < mRosterCount; ++row) {
        int primary = GetPrimaryPosition(row);
        int secondary = GetSecondaryPosition(row);
        if (primary == POSITION_PITCHER || secondary == POSITION_PITCHER
            || primary == POSITION_RELIEVER || secondary == POSITION_RELIEVER) {
            float first = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_FASTBALL_CONTROL, row);
            float second = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_PITCH2_CONTROL, row);
            float third = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_PITCH3_CONTROL, row);
            float fourth = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_PITCH4_CONTROL, row);
            float fifth = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_PITCH5_CONTROL, row);
            int newFirst = int(first + scale * first);
            int newSecond = int(second + scale * second);
            int newThird = int(third + scale * third);
            int newFourth = int(fourth + scale * fourth);
            int newFifth = int(fifth + scale * fifth);
            int minimum = mPlayers.mPitcherRatings.GetFieldMinimum(PITCHATTRIB_FASTBALL_CONTROL);
            int maximum = mPlayers.mPitcherRatings.GetFieldMaximum(PITCHATTRIB_FASTBALL_CONTROL);
            mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_FASTBALL_CONTROL, row,
                                              Clamp(newFirst, minimum, maximum));
            mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_PITCH2_CONTROL, row,
                                              Clamp(newSecond, minimum, maximum));
            mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_PITCH3_CONTROL, row,
                                              Clamp(newThird, minimum, maximum));
            mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_PITCH4_CONTROL, row,
                                              Clamp(newFourth, minimum, maximum));
            mPlayers.mPitcherRatings.WriteInt(PITCHATTRIB_PITCH5_CONTROL, row,
                                              Clamp(newFifth, minimum, maximum));
        }
        for (unsigned int i = 0; i < 2; ++i) {
            float first = mPlayers.mHandRatings[i]->ReadInt(1, row);
            float second = mPlayers.mHandRatings[i]->ReadInt(0, row);
            float firstBoost = scale * first;
            float secondBoost = scale * second;
            int boostedFirst = int(first + firstBoost);
            int boostedSecond = int(second + secondBoost);
            int newFirst = CLAMP(boostedFirst, mPlayers.mHandRatings[i]->GetFieldMinimum(1),
                                 mPlayers.mHandRatings[i]->GetFieldMaximum(1));
            int newSecond = CLAMP(boostedSecond, mPlayers.mHandRatings[i]->GetFieldMinimum(0),
                                  mPlayers.mHandRatings[i]->GetFieldMaximum(0));
            mPlayers.mHandRatings[i]->WriteInt(1, row, newFirst);
            mPlayers.mHandRatings[i]->WriteInt(0, row, newSecond);
        }
    }
}

// Keeps the club as it stands before the first pitch.
void cInGameTeam::SaveSnapshot()
{
    for (unsigned int i = 0; i < mRosterCount; ++i)
        mSavedStamina[i] = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_STAMINA, (unsigned char)i);
    mSnapshot.mLineup = mLineup;
    mSnapshot.mRecord.CopyFrom(mRecord);
}

// Lists the club's players and marks the injured ones.
void cInGameTeam::LoadRoster()
{
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int teamID = mRecord.mKey;
    mRosterCount = database->CountTeamPlayers(teamID);
    for (unsigned char i = 0; i < mRosterCount; ++i) {
        mPlayers.mEntries[i].mPlayerID = database->GetTeamPlayer(teamID, i);
        int injury = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, mPlayers.mEntries[i].mPlayerID);
        if (injury == 0)
            mPlayers.mEntries[i].mStatus = ROSTER_AVAILABLE;
        else
            mPlayers.mEntries[i].mStatus = ROSTER_INJURED;
    }
}

// Takes over one of the club's saved lineups. The starting pitcher stays, and bats where the saved
// order leaves a spot for him.
void cInGameTeam::LoadLineup(int type)
{
    if (mLineup.mType != type) {
        cDatabaseTableManager* database = lbl_8061930C;
        int designatedHitter = type == 0 || type == 2;
        mLineup.mType = type;
        unsigned char pitcher = mLineup.mPositions[POSITION_PITCHER];
        for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS;
             ++position) {
            unsigned char rosterIndex;
            if (position != POSITION_PITCHER) {
                if (position != POSITION_DESIGNATED_HITTER || designatedHitter)
                    rosterIndex = database->GetFielderIndex(mRecord.mKey, type, position);
                else
                    rosterIndex = NO_ROSTER_INDEX;
            } else {
                rosterIndex = pitcher;
            }
            if (rosterIndex != NO_ROSTER_INDEX)
                mLineup.mPositions[position] = rosterIndex;
        }
        unsigned int count = database->CountBatters(mRecord.mKey, type);
        for (unsigned int spot = 0; spot < count; ++spot) {
            unsigned char rosterIndex = database->GetBatterIndex(mRecord.mKey, type, spot);
            if (database->GetBatterPosition(mRecord.mKey, type, spot) == 0)
                mLineup.mOrder.Set(spot, pitcher);
            else
                mLineup.mOrder.Set(spot, rosterIndex);
        }
    }
}

// Fills the rotation and the relief roles from the database and sends today's starter to the mound.
// A healthy pitcher without a role takes the first one with room.
void cInGameTeam::LoadPitchingStaff()
{
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int teamID = mRecord.mKey;
    mStaff.mStarters.Clear();
    mStaff.mLongRelievers.Clear();
    mStaff.mMiddleRelievers.Clear();
    mStaff.mSetupMen.Clear();
    mStaff.mClosers.Clear();
    int longRelievers = database->CountLongRelievers(teamID);
    int middleRelievers = database->CountMiddleRelievers(teamID);
    int setupMen = database->CountSetupMen(teamID);
    int closers = database->CountClosers(teamID);
    int i;
    for (i = 0; i < 5; ++i) {
        unsigned char rosterIndex = database->GetStarterIndex(teamID, i);
        if (rosterIndex != NO_ROSTER_INDEX)
            mStaff.mStarters.Append(rosterIndex);
    }
    mStaff.mStarters.SetPosition(database->GetRotationPlace(teamID));
    AssignPosition(database->GetNextStarterIndex(teamID), POSITION_PITCHER);
    for (i = 0; i < longRelievers; ++i) {
        unsigned char rosterIndex = FindRosterIndex(database->GetLongReliever(teamID, i), 1);
        if (rosterIndex >= MAX_ROSTER_PLAYERS)
            rosterIndex = 0;
        mStaff.mLongRelievers.Append(rosterIndex);
    }
    for (i = 0; i < middleRelievers; ++i) {
        unsigned char rosterIndex = FindRosterIndex(database->GetMiddleReliever(teamID, i), 1);
        if (rosterIndex >= MAX_ROSTER_PLAYERS)
            rosterIndex = 0;
        mStaff.mMiddleRelievers.Append(rosterIndex);
    }
    for (i = 0; i < setupMen; ++i) {
        unsigned char rosterIndex = FindRosterIndex(database->GetSetupMan(teamID, i), 1);
        if (rosterIndex >= MAX_ROSTER_PLAYERS)
            rosterIndex = 0;
        mStaff.mSetupMen.Append(rosterIndex);
    }
    for (i = 0; i < closers; ++i) {
        unsigned char rosterIndex = FindRosterIndex(database->GetCloser(teamID, i), 1);
        if (rosterIndex >= MAX_ROSTER_PLAYERS)
            rosterIndex = 0;
        mStaff.mClosers.Append(rosterIndex);
    }
    unsigned int count = database->CountTeamPlayers(teamID);
    for (unsigned char spot = 0; spot < count; ++spot) {
        unsigned int playerID = database->GetTeamPlayer(teamID, spot);
        if (database->IsPitcher(playerID)
            && !database->IsStarter(teamID, playerID)
            && !database->IsLongReliever(teamID, playerID)
            && !database->IsMiddleReliever(teamID, playerID)
            && !database->IsSetupMan(teamID, playerID)
            && !database->IsCloser(teamID, playerID)) {
            unsigned char rosterIndex = FindRosterIndex(playerID, 1);
            if (rosterIndex < MAX_ROSTER_PLAYERS
                && FindPositionByRosterIndex(rosterIndex) == POSITION_NONE
                && mPlayers.mEntries[rosterIndex].mStatus == ROSTER_AVAILABLE) {
                if (!mStaff.mLongRelievers.IsFull())
                    mStaff.mLongRelievers.Append(rosterIndex);
                else if (!mStaff.mMiddleRelievers.IsFull())
                    mStaff.mMiddleRelievers.Append(rosterIndex);
                else if (!mStaff.mSetupMen.IsFull())
                    mStaff.mSetupMen.Append(rosterIndex);
                else
                    mStaff.mClosers.Append(rosterIndex);
            }
        }
    }
}

// Gives tired players the day off, as a manager would over a season.
void cInGameTeam::RestPlayers(int mode, int seasonPart)
{
    if (mode == REST_NOBODY)
        return;
    switch (mode) {
    case REST_NOBODY:
        break;
    case REST_TIRED_PLAYERS:
        RestTiredPlayers(seasonPart);
        break;
    case REST_BY_DURABILITY:
        RestPlayersByDurability(seasonPart);
        break;
    }
    RestTiredStarter();
}

// Sits out up to two players, the least fresh first, each by his own chance.
void cInGameTeam::RestTiredPlayers(int seasonPart)
{
    unsigned char items[10];
    cPickListBase<unsigned char> rested(items, 10);
    int chances[NUM_LINEUP_POSITIONS];
    GetRestChances(chances, seasonPart);
    PlayerPosition position;
    while ((position = FindHighestChance(chances)) != POSITION_NONE && rested.GetCount() < 2) {
        if (int(GetRandomFraction() * 100.0f) <= chances[position])
            RestPlayer(position, chances, rested);
        chances[position] = 0;
    }
}

// The chance in percent that a player sits out, by his freshness in tens. The five columns go down from
// left to right, but the game reads only the first (GetRestChances).
int gRestChances[10][5] = {
    { 100, 100, 100, 100, 0 },
    { 100, 100, 100, 60, 0 },
    { 80, 65, 50, 20, 0 },
    { 60, 50, 40, 0, 0 },
    { 50, 35, 25, 0, 0 },
    { 40, 20, 10, 0, 0 },
    { 20, 10, 0, 0, 0 },
    { 10, 5, 0, 0, 0 },
    { 5, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 },
};

// The chance in percent that the player at each position sits out. The column is always the first,
// because seasonPart is 0, 1 or 2 (eSeasonPart).
void cInGameTeam::GetRestChances(int* chances, int seasonPart)
{
    int column = Clamp((seasonPart - 1) / 2, 0, 5);
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        if (position == POSITION_PITCHER) {
            chances[position] = 0;
        } else {
            unsigned char rosterIndex = mLineup.mPositions[position];
            if (rosterIndex != NO_ROSTER_INDEX)
                chances[position] = gRestChances[Clamp(
                    mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_ENERGYLEVEL, rosterIndex) / 10, 0,
                    9)][column];
            else
                chances[position] = 0;
        }
    }
}

// The position with the highest chance, or POSITION_NONE when all are 0.
PlayerPosition cInGameTeam::FindHighestChance(const int* chances)
{
    int highest = 0;
    PlayerPosition found = POSITION_NONE;
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        if (chances[position] > highest) {
            highest = chances[position];
            found = position;
        }
    }
    return found;
}

// Sits out the player at a position. When nobody on the bench plays there, a starter who can moves
// over and the bench fills his place.
void cInGameTeam::RestPlayer(PlayerPosition position, int* chances,
                             cPickListBase<unsigned char>& rested)
{
    if (FindReplacement(position, rested, 0))
        return;
    PlayerPosition other = POSITION_NONE;
    for (PlayerPosition i = POSITION_PITCHER; i < NUM_LINEUP_POSITIONS; ++i) {
        if (i == position || i == POSITION_PITCHER)
            continue;
        unsigned char rosterIndex = mLineup.mPositions[i];
        if (rosterIndex == NO_ROSTER_INDEX)
            continue;
        int primary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, rosterIndex);
        int secondary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SECONDARY_POSITION, rosterIndex);
        if (CanPlayPosition(position, primary, secondary) == 1) {
            other = i;
            break;
        }
    }
    if (other != POSITION_NONE) {
        unsigned char rosterIndex = mLineup.mPositions[position];
        mLineup.mPositions[position] = mLineup.mPositions[other];
        mLineup.mPositions[other] = rosterIndex;
        if (!FindReplacement(other, rested, 0))
            FindReplacement(other, rested, 1);
        chances[other] = 0;
    } else {
        FindReplacement(position, rested, 1);
    }
}

// Sits out each player by the share of a 162-game season his durability makes him miss.
void cInGameTeam::RestPlayersByDurability(int)
{
    unsigned char items[10];
    cPickListBase<unsigned char> rested(items, 10);
    for (PlayerPosition position = POSITION_CATCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        unsigned char rosterIndex = mLineup.mPositions[position];
        if (rosterIndex != NO_ROSTER_INDEX) {
            float durability = ReadNormalizedDatabaseField(
                &mPlayers.mPlayerRatings, PLAYERATTRIB_DURABILITY, rosterIndex);
            float games = durability * 91.31f + 70.69f;
            float roll = GetRandomFraction();
            float chance = 1.0f - games / 162.0f;
            if (chance < 0.01f)
                chance = 0.01f;
            if (chance > 0.7f)
                chance = 0.7f;
            if (roll < chance || mPlayers.mEntries[rosterIndex].mStatus == ROSTER_INJURED)
                FindReplacement(position, rested, 0);
        }
    }
}

// Lets a reliever start when the starter is worn out, and now and then for the last two of the
// rotation.
void cInGameTeam::RestTiredStarter()
{
    cDatabaseTableManager* database = lbl_8061930C;
    int pitcher = GetPlayerAtPosition(POSITION_PITCHER);
    int spot = 0;
    database->FindStarter(mRecord.mKey, pitcher, &spot);
    float chance = 0.0f;
    if (spot == 3) {
        chance = 0.05f;
    } else if (spot == 4) {
        chance = 0.15f;
    } else {
        unsigned char rosterIndex = FindRosterIndex(pitcher, 1);
        int energy = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_CURRENT_STAMINA_NL, rosterIndex);
        int maximum = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_STAMINA, rosterIndex);
        float ratio = Ratio(energy, maximum);
        if (ratio < 0.7f)
            chance = 1.0f;
    }
    float roll = GetRandomFraction();
    if (roll < chance)
        StartReliever();
}

// Puts a random bench player in at a position and adds the player he replaces to rested. It looks
// first at the club's depth chart, then at players of that position, then at their second
// positions; allowAny goes on to the same part of the field and then to anyone but a pitcher.
int cInGameTeam::FindReplacement(PlayerPosition position, cPickListBase<unsigned char>& rested,
                                 int allowAny)
{
    unsigned int items[19];
    cPickListBase<unsigned int> candidates(items, 19);
    candidates.Clear();
    unsigned char depthItems[10];
    cPickListBase<unsigned char> depth(depthItems, 10);
    GetDepthChart(position, depth);
    unsigned int count = mRosterCount;
    if (depth.GetCount()) {
        for (unsigned char i = 0; i < count; ++i) {
            if (FindPositionByRosterIndex(i) == POSITION_NONE && rested.Find(i) == -1
                && depth.Find(i) != -1)
                candidates.Append(i);
        }
    }
    if (!candidates.GetCount()) {
        for (unsigned char i = 0; i < count; ++i) {
            if (FindPositionByRosterIndex(i) == POSITION_NONE && rested.Find(i) == -1
                && CanPlayPosition(position, mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, i)) == 1)
                candidates.Append(i);
        }
    }
    if (!candidates.GetCount()) {
        for (unsigned char i = 0; i < count; ++i) {
            if (FindPositionByRosterIndex(i) == POSITION_NONE && rested.Find(i) == -1) {
                int primary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, i);
                int secondary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SECONDARY_POSITION, i);
                if (CanPlayPosition(position, primary, secondary) == 1)
                    candidates.Append(i);
            }
        }
    }
    if (!candidates.GetCount() && allowAny == 1) {
        int group = GetFieldGroup(position);
        for (unsigned char i = 0; i < count; ++i) {
            if (FindPositionByRosterIndex(i) == POSITION_NONE && rested.Find(i) == -1) {
                int primary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, i);
                int secondary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SECONDARY_POSITION, i);
                int fits = 0;
                if (group == FIELD_GROUP_INFIELD) {
                    switch (primary) {
                    case POSITION_FIRST_BASE:
                    case POSITION_SECOND_BASE:
                    case POSITION_THIRD_BASE:
                    case POSITION_SHORTSTOP:
                    case POSITION_INFIELD:
                    case POSITION_UTILITY:
                        fits = 1;
                        break;
                    }
                    switch (secondary) {
                    case POSITION_FIRST_BASE:
                    case POSITION_SECOND_BASE:
                    case POSITION_THIRD_BASE:
                    case POSITION_SHORTSTOP:
                    case POSITION_INFIELD:
                    case POSITION_UTILITY:
                        fits = 1;
                        break;
                    }
                } else if (group == FIELD_GROUP_OUTFIELD) {
                    switch (primary) {
                    case POSITION_LEFT_FIELD:
                    case POSITION_CENTER_FIELD:
                    case POSITION_RIGHT_FIELD:
                    case POSITION_OUTFIELD:
                    case POSITION_UTILITY:
                        fits = 1;
                        break;
                    }
                    switch (secondary) {
                    case POSITION_LEFT_FIELD:
                    case POSITION_CENTER_FIELD:
                    case POSITION_RIGHT_FIELD:
                    case POSITION_OUTFIELD:
                    case POSITION_UTILITY:
                        fits = 1;
                        break;
                    }
                } else {
                    fits = 1;
                }
                if (fits == 1)
                    candidates.Append(i);
            }
        }
    }
    if (!candidates.GetCount() && allowAny == 1) {
        for (unsigned char i = 0; i < count; ++i) {
            if (FindPositionByRosterIndex(i) == POSITION_NONE && rested.Find(i) == -1) {
                int primary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, i);
                int secondary = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_SECONDARY_POSITION, i);
                if ((primary != POSITION_PITCHER && primary != POSITION_RELIEVER)
                    || (secondary != POSITION_PITCHER && secondary != POSITION_RELIEVER))
                    candidates.Append(i);
            }
        }
    }
    int found = 0;
    unsigned int candidateCount = candidates.GetCount();
    if (candidateCount) {
        unsigned char replacement =
            candidates[candidateCount > 1 ? RandomIndex(candidateCount) : 0];
        unsigned char replaced = mLineup.mPositions[position];
        mLineup.mPositions[position] = replacement;
        for (unsigned char spot = 0; spot < mLineup.mOrder.GetCount(); ++spot) {
            if (mLineup.mOrder[spot] == replaced) {
                mLineup.mOrder.Set(spot, replacement);
                break;
            }
        }
        rested.Append(replaced);
        found = 1;
    }
    return found;
}

// The players the club lists for a position, best first.
void cInGameTeam::GetDepthChart(PlayerPosition position, cPickListBase<unsigned char>& players)
{
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int count = database->CountLabelRows();
    unsigned int key = database->GetOrganization(mRecord.mKey);
    players.Clear();
    for (unsigned int row = 0; row < count; ++row) {
        if (database->GetLabelRowWord(row) == key) {
            for (unsigned char i = 0; i < 10; ++i) {
                unsigned int playerID = database->ReadPayloadRowWord(key, position, i);
                if (playerID) {
                    unsigned char rosterIndex = FindRosterIndex(playerID, 0);
                    if (rosterIndex != NO_ROSTER_INDEX)
                        players.Append(rosterIndex);
                }
            }
        }
    }
}

// Gives the start to a random long reliever if he is healthy and rested.
void cInGameTeam::StartReliever()
{
    unsigned int count = mStaff.mLongRelievers.GetCount();
    if (count) {
        unsigned char rosterIndex = mStaff.mLongRelievers[(unsigned char)(rand() % count)];
        int injury = mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_INJURYTYPE, rosterIndex);
        int energy = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_CURRENT_STAMINA_NL, rosterIndex);
        int maximum = mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_STAMINA, rosterIndex);
        if (!injury && energy >= maximum)
            SetPitcher(mPlayers.mEntries[rosterIndex].mPlayerID);
    }
}

// Whether the pitcher has a no-hitter: alone on the mound for more than eight innings without a hit. It
// never counts in a scenario.
int cInGameTeam::HasNoHitter(int rosterIndex)
{
    bool noHitter = GetPitchingSplitAverage(PITCHING_HITS, rosterIndex, ALL_STAT_SPLITS, STATS_THIS_GAME) == 0.0f;
    noHitter = noHitter && mPitchersUsedCount == 1;
    noHitter = noHitter && GetPitchingStat(PITCHING_INNINGS, rosterIndex, STATS_THIS_GAME) > 8;
    return noHitter && !cFESettings::Get()->IsScenario();
}

// Whether the no-hitter is a perfect game: no batter hit, no walk and no error.
int cInGameTeam::HasPerfectGame(int rosterIndex)
{
    bool perfect = true;
    perfect = perfect && HasNoHitter(rosterIndex);
    perfect = perfect
        && GetPitchingSplitStat(PITCHING_HIT_BATTERS, rosterIndex, ALL_STAT_SPLITS, STATS_THIS_GAME) == 0;
    perfect = perfect && GetPitchingSplitStat(PITCHING_WALKS, rosterIndex, ALL_STAT_SPLITS, STATS_THIS_GAME) == 0;
    return perfect && GetErrors() == 0;
}

// The player's place among the leaders in a batting category, or -1.
int cInGameTeam::GetBattingRank(unsigned char rosterIndex, int field, int level) const
{
    if (level == 1)
        return mPlayers.mEntries[rosterIndex].mSeasonBattingRanks[field];
    if (level == 0)
        return mPlayers.mEntries[rosterIndex].mBattingRanks[field];
    return -1;
}

// Sets how far the manager's argument moves the contact, the power and the pitch control of the team.
void cInGameTeam::SetMoodBoost(int boost)
{
    mMoodBoost = boost;
    mAttributeModifier.Set(ATTR_CONTACT, mMoodBoost);
    mAttributeModifier.Set(ATTR_POWER, mMoodBoost);
    mAttributeModifier.Set(ATTR_PITCHCONTROL, mMoodBoost);
}

// Moves them by a little more.
void cInGameTeam::AddMoodBoost(int amount)
{
    SetMoodBoost(mMoodBoost + amount);
}
