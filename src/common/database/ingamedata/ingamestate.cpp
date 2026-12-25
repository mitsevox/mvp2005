// ingamestate.cpp: a game in progress: setting up the two clubs, the runners on base and the count
// (ingamestate.h). The file name is ours. Built inside database_all.cpp. The functions run from
// 0x80080B98 to 0x800820C0; neither end is marked by a file name in the binary.
#include "common/database/ingamedata/ingamestate.h"

#include "common/database/databasecolumns.h"

// Empties the base.
void cInGameBaseRunner::Clear()
{
    mHasConsideredSteal = 0;
    mEarned = 0;
    mRosterIndex = NO_ROSTER_INDEX;
    mPitcherIndex = NO_ROSTER_INDEX;
}

// Puts a runner on the base. An index past the end of any roster counts as nobody.
void cInGameBaseRunner::Set(int rosterIndex, int pitcherIndex, int earned)
{
    mHasConsideredSteal = 0;
    mEarned = earned;
    mRosterIndex = rosterIndex;
    mPitcherIndex = pitcherIndex;
    if (rosterIndex > 28 && rosterIndex != NO_ROSTER_INDEX)
        mRosterIndex = NO_ROSTER_INDEX;
    if (pitcherIndex > 28 && pitcherIndex != NO_ROSTER_INDEX)
        mPitcherIndex = NO_ROSTER_INDEX;
}

// Empties both clubs and goes back to the first pitch.
void cInGameState::Reset()
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side)
        mTeams[side].Reset();
    mFavorite = NUM_TEAM_SIDES;
    mFavoriteOdds = 0.0f;
    mRatingBoost[TEAM_HOME] = 0.0f;
    mRatingBoost[TEAM_AWAY] = 0.0f;
    mNextVisitor = 0;
    ResetSituation();
    mSavedState.Reset();
}

// Starts the game over from its first pitch.
void cInGameState::RestoreSnapshot()
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side)
        mTeams[side].RestoreSnapshot();
    ResetSituation();
    mState = mSavedState;
}

// Keeps both clubs and the situation as they stand before the first pitch.
void cInGameState::SaveSnapshot()
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side)
        mTeams[side].SaveSnapshot();
    mSavedState = mState;
}

// Names the two clubs.
void cInGameState::SetTeams(unsigned int homeTeamID, unsigned int awayTeamID)
{
    mTeams[TEAM_HOME].mRecord.SetKey(homeTeamID);
    mTeams[TEAM_AWAY].mRecord.SetKey(awayTeamID);
}

// Copies both clubs from the database for a game. A positive boost helps the home team and hurts
// the away team by the same amount; keep leaves both clubs as they are.
void cInGameState::Setup(const cTeamSetup* home, const cTeamSetup* away, int ratingsOnly, int keep,
                         float boost)
{
    if (!keep)
        Reset();
    mRatingBoost[TEAM_HOME] = boost;
    mRatingBoost[TEAM_AWAY] = -boost;
    mTeams[TEAM_HOME].Setup(home, ratingsOnly, keep, mRatingBoost[TEAM_HOME]);
    mTeams[TEAM_AWAY].Setup(away, ratingsOnly, keep, mRatingBoost[TEAM_AWAY]);
    if (ratingsOnly == 0) {
        ChooseFavorite();
        LoadRecordHolders();
    }
}

// Sets up a batting practice between two players of one club.
void cInGameState::SetupMatchup(unsigned int teamID, int pitcherID, int hitterID)
{
    Reset();
    mTeams[TEAM_HOME].SetupPitcher(teamID, pitcherID, 0);
    mTeams[TEAM_AWAY].SetupHitter(teamID, hitterID);
}

// Sets up a pitcher with a catcher, for a practice.
void cInGameState::SetupPitcher(unsigned int teamID, int playerID)
{
    Reset();
    mTeams[TEAM_HOME].SetupPitcher(teamID, playerID, 1);
}

// Sets up a whole batting order, for a practice.
void cInGameState::SetupLineup(unsigned int teamID, unsigned int lineupType)
{
    mTeams[TEAM_AWAY].SetupLineup(teamID, lineupType);
}

// Sets up a pitcher of one club, with a catcher, against a hitter of another.
void cInGameState::SetupMatchup(unsigned int pitcherTeamID, unsigned int hitterTeamID, int pitcherID,
                                int hitterID)
{
    Reset();
    mTeams[TEAM_HOME].SetupPitcher(pitcherTeamID, pitcherID, 1);
    mTeams[TEAM_AWAY].SetupHitter(hitterTeamID, hitterID);
}

// Sets up the same matchup as the four-player form above; what tells their two practices apart is
// unknown.
void cInGameState::Unk80081088(unsigned int pitcherTeamID, unsigned int hitterTeamID, int pitcherID,
                               int hitterID)
{
    Reset();
    mTeams[TEAM_HOME].SetupPitcher(pitcherTeamID, pitcherID, 1);
    mTeams[TEAM_AWAY].SetupHitter(hitterTeamID, hitterID);
}

// Fills in the all-time records that players chase, for the commentary and the screens to compare
// with.
void cInGameState::LoadRecordHolders()
{
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_HITS, "Pete", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_HITS, "Rose", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_HITS, 4256);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_HITS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_RUNS, "Ricky", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_RUNS, "Henderson", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_RUNS, 2295);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_RUNS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_STEALS, "Ricky", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_STEALS, "Henderson", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_STEALS, 1406);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_STEALS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_HOME_RUNS, "Hank", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_HOME_RUNS, "Aaron", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_HOME_RUNS, 755);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_HOME_RUNS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_HITS_MILESTONE, "Not", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_HITS_MILESTONE, "Applicable", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_HITS_MILESTONE, 3000);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_HITS_MILESTONE, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_HOME_RUNS_MILESTONE, "Not", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_HOME_RUNS_MILESTONE, "Applicable", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_HOME_RUNS_MILESTONE, 500);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_HOME_RUNS_MILESTONE, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_RUNS_BATTED_IN, "Hank", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_RUNS_BATTED_IN, "Aaron", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_RUNS_BATTED_IN, 2297);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_RUNS_BATTED_IN, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_HITS, "Ichiro", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_HITS, "Suzuki", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_HITS, 262);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_HITS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_RUNS, "Billy", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_RUNS, "Hamilton", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_RUNS, 192);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_RUNS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_STEALS, "Hugh", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_STEALS, "Nicol", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_STEALS, 138);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_STEALS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_DOUBLES, "Earl", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_DOUBLES, "Webb", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_DOUBLES, 67);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_DOUBLES, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_TRIPLES, "Chief", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_TRIPLES, "Wilson", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_TRIPLES, 36);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_TRIPLES, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_HOME_RUNS, "Barry", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_HOME_RUNS, "Bonds", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_HOME_RUNS, 73);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_HOME_RUNS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_RUNS_BATTED_IN, "Hack", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_RUNS_BATTED_IN, "Wilson", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_RUNS_BATTED_IN, 191);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_RUNS_BATTED_IN, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_WALKS, "Barry", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_WALKS, "Bonds", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_WALKS, 232);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_WALKS, 1);
    mBattingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_STRIKEOUTS, "Adam", 0);
    mBattingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_STRIKEOUTS, "Dunn", 0);
    mBattingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_STRIKEOUTS, 195);
    mBattingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_STRIKEOUTS, 1);

    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_PITCHER_STRIKEOUTS, "Nolan", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_PITCHER_STRIKEOUTS, "Ryan", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_PITCHER_STRIKEOUTS, 5714);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_PITCHER_STRIKEOUTS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_SAVES, "Lee", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_SAVES, "Smith", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_SAVES, 478);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_SAVES, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_PITCHER_WALKS, "Nolan", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_PITCHER_WALKS, "Ryan", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_PITCHER_WALKS, 2795);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_PITCHER_WALKS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_CAREER_WINS, "Cy", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_CAREER_WINS, "Young", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_CAREER_WINS, 511);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_CAREER_WINS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_PITCHER_STRIKEOUTS, "C", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_PITCHER_STRIKEOUTS, "Buffinton", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_PITCHER_STRIKEOUTS, 417);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_PITCHER_STRIKEOUTS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_PITCHER_GAMES, "Mike", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_PITCHER_GAMES, "Marshall", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_PITCHER_GAMES, 106);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_PITCHER_GAMES, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_SAVES, "Bobby", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_SAVES, "Thigpen", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_SAVES, 57);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_SAVES, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_PITCHER_WALKS, "A", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_PITCHER_WALKS, "Rusie", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_PITCHER_WALKS, 289);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_PITCHER_WALKS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_STARTS, "John", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_STARTS, "Clarkson", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_STARTS, 72);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_STARTS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_COMPLETE_GAMES, "John", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_COMPLETE_GAMES, "Clarkson", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_COMPLETE_GAMES, 68);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_COMPLETE_GAMES, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_SHUTOUTS, "Grover", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_SHUTOUTS, "Alexander", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_SHUTOUTS, 16);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_SHUTOUTS, 1);
    mPitchingRecords.WriteText(RECORD_FIRST_NAME, RECORD_SEASON_WINS, "A", 0);
    mPitchingRecords.WriteText(RECORD_LAST_NAME, RECORD_SEASON_WINS, "Spalding", 0);
    mPitchingRecords.WriteInt(RECORD_VALUE, RECORD_SEASON_WINS, 54);
    mPitchingRecords.WriteInt(RECORD_UNK1, RECORD_SEASON_WINS, 1);
}

// Whether the lineup in use bats a designated hitter for the pitcher.
int cInGameTeam::UsesDesignatedHitter()
{
    switch (mLineup.mType) {
    case 0:
    case 2:
        return 1;
    case 1:
    case 3:
    case 4:
        return 0;
    }
    return 0;
}

// Brings a player into the game. If the man he replaces is on base, he takes over there and the run
// stays with the pitcher who allowed it.
void cInGameState::Substitute(TeamSide side, PlayerPosition position, unsigned char rosterIndex)
{
    cInGameTeam& team = mTeams[side];
    int replaced = team.mLineup.mPositions[position];
    team.Substitute(rosterIndex, position);
    if (team.mLineup.mPositions[position] == rosterIndex && side == GetBattingSide()) {
        for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base) {
            if (GetBaseRunner(base)->mRosterIndex == replaced) {
                int earned = GetBaseRunner(base)->mEarned;
                int pitcherIndex = GetBaseRunner(base)->mPitcherIndex;
                SetBaseRunner(base, rosterIndex, pitcherIndex, earned);
            }
        }
    }
}

// Puts a runner on a base.
void cInGameState::SetBaseRunner(FieldBase base, int rosterIndex, int pitcherIndex, int earned)
{
    mState.mBases[base].Set(rosterIndex, pitcherIndex, earned);
}

// Empties a base.
void cInGameState::ClearBaseRunner(FieldBase base)
{
    mState.mBases[base].Clear();
}

// The runner on a base.
cInGameBaseRunner* cInGameState::GetBaseRunner(FieldBase base)
{
    return &mState.mBases[base];
}

// The runner on a base, to read only.
const cInGameBaseRunner* cInGameState::GetBaseRunner(FieldBase base) const
{
    return &mState.mBases[base];
}

// Moves a runner from one base to another.
void cInGameState::MoveBaseRunner(FieldBase from, FieldBase to)
{
    cInGameBaseRunner* source = GetBaseRunner(from);
    GetBaseRunner(to)->Set(source->mRosterIndex, source->mPitcherIndex, source->mEarned);
    source->Clear();
}

// Clears the count for the next batter.
void cInGameState::ResetCount()
{
    mState.mBalls = 0;
    mState.mStrikes = 0;
    mState.mFouls = 0;
    mState.mTwoStrikeFouls = 0;
}

// Picks the club with the better record as the favorite and works out its odds. Clubs of different
// levels have no favorite. With fewer than ten games played by either club, last season's records
// count.
void cInGameState::ChooseFavorite()
{
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int homeTeam = mTeams[TEAM_HOME].mRecord.mKey;
    unsigned int awayTeam = mTeams[TEAM_AWAY].mRecord.mKey;
    int favorite = NUM_TEAM_SIDES;
    int homeLevel = database->GetTeamLevel(homeTeam);
    int awayLevel = database->GetTeamLevel(awayTeam);
    float odds = 1.0f;
    if (homeLevel == awayLevel) {
        int homeWins = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, homeTeam, 1));
        int homeLosses = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, homeTeam, 1));
        int homeGames = homeWins + homeLosses;
        int awayWins = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, awayTeam, 1));
        int awayLosses = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, awayTeam, 1));
        int awayGames = awayWins + awayLosses;
        if (homeGames < 10 || awayGames < 10) {
            homeWins = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, homeTeam, 0));
            homeLosses = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, homeTeam, 0));
            homeGames = homeWins + homeLosses;
            awayWins = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, awayTeam, 0));
            awayLosses = int(database->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, awayTeam, 0));
            awayGames = awayWins + awayLosses;
        }
        float homePercentage = WinningPercentage(homeWins, homeGames);
        float awayPercentage = WinningPercentage(awayWins, awayGames);
        float homeOdds = GetRecordOdds(homeGames, homeWins, awayPercentage);
        float awayOdds = GetRecordOdds(awayGames, awayWins, homePercentage);
        if (homePercentage > awayPercentage) {
            favorite = TEAM_HOME;
            odds = homeOdds;
        } else if (homePercentage < awayPercentage) {
            favorite = TEAM_AWAY;
            odds = awayOdds;
        }
    }
    mFavorite = favorite;
    mFavoriteOdds = odds;
}

// Goes back to the top of the first inning with nobody on.
void cInGameState::ResetSituation()
{
    mState.Reset();
}
