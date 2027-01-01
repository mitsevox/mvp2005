// backend.cpp: the game's scorekeeper (backend.h). Part of the database object.
#include "common/database/concessionstands.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/pitchlog.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/season.h"
#include "common/inifile.h"
#include "gc/exception/maingameloop.h"
#include "common/render/native_render_api.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/stadium.h"

// Builds the scorekeeper with a fresh game and default settings.
cBackend::cBackend(cGameConditions* conditions) : mConditions(conditions), mSettings(0)
{
    mRandom.Reset();
    if (!mSettings)
        mSettings = new ((cMemHeap*)0) cGameSettings;
    Reset();
}

// The settings belong to the scorekeeper and go with it.
cBackend::~cBackend()
{
    if (mSettings) {
        delete mSettings;
        mSettings = 0;
    }
}

// Clears everything for a new game.
void cBackend::Reset()
{
    mGame.GetState()->Reset();
    mGame.Reset();
    mConditions->Reset();
    ClearPlay();
    if (gRenderManager)
        gRenderManager->GetClientPool()->ResetQueues();
    mRandomSeed = 0;
}

// Starts the same game over from the first pitch.
void cBackend::Restart()
{
    mGame.GetState()->RestoreSnapshot();
    mGame.Reset();
    mConditions->ClearLog();
    ClearPlay();
    OnStartOfGame();
}

// Sets the day the game is played on and its place in the schedule.
void cBackend::SetDate(int level, int seasonGame, int day, int timeOfDay)
{
    mConditions->mDate = GetDayDate(day);
    mConditions->mLevel = level;
    mConditions->mSeasonGame = seasonGame;
    mConditions->mTimeOfDay = timeOfDay;
}

// Sets whether the game is played by day, in the evening or at night.
void cBackend::SetTimeOfDay(int timeOfDay)
{
    mConditions->mTimeOfDay = timeOfDay;
}

// Whether both clubs are all-star teams.
int cBackend::IsAllStarGame() const
{
    int allStars = 1;
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        const cInGameTeam& team = mGame.GetState()->mTeams[side];
        if (!IsAllStarTeam(team.mRecord.mKey))
            allStars = 0;
    }
    return allStars;
}

// Whether this is the all-star game of a dynasty or owner mode season.
int cBackend::IsSeasonAllStarGame() const
{
    if (mSettings->GetGameMode() == GAMEMODE_DYNASTYMODE
        || mSettings->GetGameMode() == GAMEMODE_OWNERMODE)
        return IsAllStarGame();
    return 0;
}

// Takes the "Debug Game" part of the options file, as WriteDebugSettings writes it: the stadium, who
// plays, how hard the game is for each side, how the user fields and the two teams. A minigame's
// stadium brings its minigame. The shipping game finds no option, so nothing is ever taken. What the
// options go to is a guess from their names, and how a team was found by its text is not known.
void cBackend::ReadDebugGame()
{
    char awayTeam[80];
    char homeTeam[80];
    int stadium = mConditions->mStadium;
    if (gIniFile->GetInt("force_set_stadium", 0))
        stadium = gIniFile->GetInt("set_stadium", 0);
    int gameMode = mSettings->GetGameMode();
    switch (stadium) {
    case STADIUM_MIN1DAY:
        gameMode = GAMEMODE_BATTINGMINIGAME2;
        break;
    case STADIUM_MIN2DAY:
        gameMode = GAMEMODE_PITCHINGMINIGAME;
        break;
    }
    if (gIniFile->GetInt("force_set_stadium", 0)) {
        mConditions->SetStadium(stadium);
        mSettings->SetGameMode(gameMode);
        mSettings->SetController(TEAM_HOME, gIniFile->GetInt("home_controller", 0) ? 0 : -1);
        mSettings->SetController(TEAM_AWAY, gIniFile->GetInt("away_controller", 0) ? 0 : -1);
        mSettings->SetDifficulty(TEAM_HOME, gIniFile->GetInt("home_skill_level", 0) - 1);
        mSettings->SetDifficulty(TEAM_AWAY, gIniFile->GetInt("away_skill_level", 0) - 1);
        mSettings->mMode = gIniFile->GetInt("fielding_mode", 0);
        gIniFile->GetString("away_team", awayTeam);
        gIniFile->GetString("home_team", homeTeam);
    }
}

// Whether this is the game the conditions are for.
int cBackend::OwnsConditions()
{
    return this == mConditions->mBackend;
}

// Makes this the game the conditions are for.
void cBackend::ClaimConditions()
{
    mConditions->mBackend = this;
}

// The batters the club's pitchers have walked.
int cBackend::GetWalks(int side)
{
    cInGameTeam& team = mGame.GetState()->mTeams[side];
    int walks = 0;
    for (int i = 0; i < team.mPitchersUsedCount; ++i) {
        int row = team.FindRosterIndex(team.mPitchersUsed[(unsigned char)i].mPlayerID, 1);
        walks += team.GetPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    }
    return walks;
}

// Hands each event of play to the function that scores it.
void cBackend::OnEvent(int code, cGameEvent* payload, int)
{
    switch (code) {
    case BALLEVENT_PITCH_RELEASED:
        OnPitchReleased(GAME_EVENT(cPitchReleasedEvent, payload, code));
        break;
    case BALLEVENT_STRIKE:
        OnStrike();
        break;
    case BALLEVENT_BALL:
        OnBall(GAME_EVENT(cBallEvent, payload, code));
        break;
    case BALLEVENT_FOUL:
        OnFoul();
        break;
    case BALLEVENT_HIT:
        OnHit();
        break;
    case UMPIREEVENT_WALK:
        OnWalk(GAME_EVENT(cWalkEvent, payload, code));
        break;
    case UMPIREEVENT_RUNNEROUT:
        OnRunnerOut(GAME_EVENT(cRunnerOutEvent, payload, code));
        break;
    case PLAYEREVENT_NEW_BATTER:
        OnNewBatter(GAME_EVENT(cNewBatterEvent, payload, code));
        break;
    case PLAYEREVENT_NEW_PITCHER:
        OnNewPitcher(GAME_EVENT(cGameEvent, payload, code));
        break;
    case PLAYEREVENT_STOLENBASE:
        OnStolenBase(GAME_EVENT(cStolenBaseEvent, payload, code));
        break;
    case PLAYEREVENT_RUNNER_SCORES:
        OnRunnerScores(GAME_EVENT(cRunnerScoresEvent, payload, code));
        break;
    case PLAYEREVENT_PICKEDOFFRUNNER:
        OnPickedOffRunner(GAME_EVENT(cPickedOffRunnerEvent, payload, code));
        break;
    case PLAYEREVENT_INJURY:
        OnInjury(GAME_EVENT(cInjuryEvent, payload, code));
        break;
    case PLAYEREVENT_EJECTION:
        OnEjection(GAME_EVENT(cEjectionEvent, payload, code));
        break;
    case PLAYEREVENT_HITRESULT:
        OnHitResult(GAME_EVENT(cHitResultEvent, payload, code));
        break;
    case PLAYEREVENT_SACRIFICEHIT:
        OnSacrificeHit(GAME_EVENT(cSacrificeHitEvent, payload, code));
        break;
    case PLAYEREVENT_STATISTIC_PUT_OUT:
        OnPutOut(GAME_EVENT(cPutOutEvent, payload, code));
        break;
    case PLAYEREVENT_STATISTIC_ERROR:
        OnError(GAME_EVENT(cErrorEvent, payload, PLAYEREVENT_STATISTIC_ERROR));
        break;
    case PLAYEREVENT_STATISTIC_ASSIST:
        OnAssist(GAME_EVENT(cAssistEvent, payload, code));
        break;
    case PLAYEREVENT_STATISTIC_GAMES:
        OnGames(GAME_EVENT(cPlayerGamesEvent, payload, code));
        break;
    case BASEBALLEVENT_START_OF_GAME:
        OnStartOfGame();
        break;
    case BASEBALLEVENT_START_OF_HALF_INNING:
        OnStartOfHalfInning(GAME_EVENT(cStartOfHalfInningEvent, payload, code));
        break;
    case BASEBALLEVENT_END_OF_PLAY:
        OnEndOfPlay();
        break;
    case BASEBALLEVENT_END_OF_HALF_INNING:
        OnEndOfHalfInning(GAME_EVENT(cEndOfHalfInningEvent, payload, code));
        break;
    case BASEBALLEVENT_END_OF_INNING:
        OnEndOfInning();
        break;
    case BASEBALLEVENT_END_OF_GAME:
        OnEndOfGame();
        break;
    case STATEVENT_PITCH_DROPPED3RDSTRIKE:
        OnDroppedThirdStrike();
        break;
    case STATEVENT_PITCH_WILD:
        OnWildPitch();
        break;
    case STATEVENT_PITCH_PASSEDBALL:
        OnWildPitch();
        break;
    case TEAMEVENT_PLAYER_SUBSTITUTION:
        OnSubstitution(GAME_EVENT(cPlayerSubstitutionEvent, payload, code));
        break;
    case TEAMEVENT_PLAYER_DOUBLESWITCH:
        OnDoubleSwitch(GAME_EVENT(cDoubleSwitchEvent, payload, code));
        break;
    }
}

// Adds the finished game to the season: the clubs' records, injuries and suspensions, and every
// player's totals for the season, the year with this club and his career. The season's all-star
// game adds nothing to the players' totals. It only decides the award for its best player.
void cBackend::SaveToSeason()
{
    cDatabaseTableManager* database = gDatabase;
    int homeID = mGame.GetState()->mTeams[TEAM_HOME].mRecord.mKey;
    int awayID = mGame.GetState()->mTeams[TEAM_AWAY].mRecord.mKey;
    int homeRuns = mGame.GetState()->mTeams[TEAM_HOME].GetRuns();
    int awayRuns = mGame.GetState()->mTeams[TEAM_AWAY].GetRuns();
    // The second half of the season has columns of its own.
    int isSecondHalf = database->GetGameSeasonHalf(mConditions->mSeasonGame, mConditions->mLevel);
    int wins = isSecondHalf ? TEAM_RECORD_ROW_SECOND_HALF_WINS : TEAM_RECORD_ROW_WINS;
    int losses = !isSecondHalf ? TEAM_RECORD_ROW_LOSSES : TEAM_RECORD_ROW_SECOND_HALF_LOSSES;
    if (homeRuns > awayRuns) {
        database->WriteLookupPairIntByKey(
            wins, homeID, 1, database->ReadLookupPairIntByKey(wins, homeID, 1) + 1);
        database->WriteLookupPairIntByKey(
            losses, awayID, 1, database->ReadLookupPairIntByKey(losses, awayID, 1) + 1);
        database->WriteLookupTailIntByKey(0, homeID,
                                          database->ReadLookupTailIntByKey(0, homeID) + 1);
        database->WriteLookupTailIntByKey(1, awayID,
                                          database->ReadLookupTailIntByKey(1, awayID) + 1);
    } else {
        database->WriteLookupPairIntByKey(
            wins, awayID, 1, database->ReadLookupPairIntByKey(wins, awayID, 1) + 1);
        database->WriteLookupPairIntByKey(
            losses, homeID, 1, database->ReadLookupPairIntByKey(losses, homeID, 1) + 1);
        database->WriteLookupTailIntByKey(0, awayID,
                                          database->ReadLookupTailIntByKey(0, awayID) + 1);
        database->WriteLookupTailIntByKey(1, homeID,
                                          database->ReadLookupTailIntByKey(1, homeID) + 1);
    }
    SaveInjuries();
    AgeInjuries();
    if (IsSeasonAllStarGame() == 1) {
        cSeasonAwards* awards = cSeason::Get()->GetAwards();
        awards->AddAward(AWARD_ALL_STAR_GAME, awards->PickSeriesMVP(AWARD_ALL_STAR_GAME));
    } else {
        int levels[NUM_TEAM_SIDES];
        int statLevels[NUM_TEAM_SIDES];
        levels[TEAM_HOME] = database->GetTeamLevel(homeID);
        levels[TEAM_AWAY] = database->GetTeamLevel(awayID);
        statLevels[TEAM_HOME] = GetLevelStatSet(levels[TEAM_HOME], 1);
        statLevels[TEAM_AWAY] = GetLevelStatSet(levels[TEAM_AWAY], 1);
        cSeason* season = cSeason::Get();
        short year = GetDayDate(database->GetCurrentDay()).year;
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            cInGameTeam& team = mGame.GetState()->mTeams[side];
            int teamID = team.mRecord.mKey;
            int statLevel = statLevels[side];
            unsigned int count = team.mRosterCount;
            for (unsigned char i = 0; i < count; ++i) {
                int playerID = team.mPlayers.mEntries[i].mPlayerID;
                int player = database->GetPlayerRow(playerID);
                int pitcher = database->GetPitcherRow(playerID);
                bool isPitcher = database->IsPitcher(playerID) && pitcher != -1;
                bool savesBatting = levels[side] == 0;
                bool savesPitching = levels[side] == 0 && isPitcher == true;
                bool logsBatting = season->IsRegularSeason() == true && !isPitcher;
                bool logsPitching = season->IsRegularSeason() == true && isPitcher == true;
                bool countsBatting = season->IsRegularSeason() == true && statLevel <= 1;
                bool countsPitching =
                    season->IsRegularSeason() == true && statLevel <= 1 && isPitcher == true;
                unsigned int stat;
                unsigned int split;

                if (team.GetPlayerStatus(i) == ROSTER_EJECTED) {
                    int days = GetSuspensionDays(playerID, teamID);
                    if (days > 0) {
                        database->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, player, days);
                        database->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, player, INJURY_SUSPENDED);
                    }
                }

                // A batter's year with this club.
                if (logsBatting == true) {
                    DatabaseTreeAttachmentPayload log;
                    MEM_clear(&log, sizeof(log));
                    log.mBatting.mGames = team.GetBattingStat(BATTING_GAMES, i, STATS_THIS_GAME);
                    log.mBatting.mAtBats = int(team.GetBattingSplitAverage(
                        BATTING_AT_BATS, i, ALL_STAT_SPLITS, STATS_THIS_GAME));
                    log.mBatting.mHits = int(team.GetBattingSplitAverage(
                        BATTING_HITS, i, ALL_STAT_SPLITS, STATS_THIS_GAME));
                    log.mBatting.mHomeRuns = team.GetBattingSplitStat(
                        BATTING_HOME_RUNS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mBatting.mRunsBattedIn = team.GetBattingSplitStat(
                        BATTING_RUNS_BATTED_IN, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mBatting.mRuns = team.GetBattingStat(BATTING_RUNS, i, STATS_THIS_GAME);
                    log.mBatting.mSteals = team.GetBattingStat(BATTING_STEALS, i, STATS_THIS_GAME);
                    log.mBatting.mCaughtStealing =
                        team.GetBattingStat(BATTING_CAUGHT_STEALING, i, STATS_THIS_GAME);
                    log.mBatting.mTotalBases = int(team.GetBattingSplitAverage(
                        BATTING_TOTAL_BASES, i, ALL_STAT_SPLITS, STATS_THIS_GAME));
                    log.mBatting.mStrikeouts = team.GetBattingSplitStat(
                        BATTING_STRIKEOUTS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mBatting.mWalks =
                        team.GetBattingSplitStat(BATTING_WALKS, i, ALL_STAT_SPLITS,
                                                 STATS_THIS_GAME)
                        + team.GetBattingSplitStat(BATTING_HIT_BY_PITCH, i, ALL_STAT_SPLITS,
                                                   STATS_THIS_GAME);
                    log.mBatting.mSacrificeFlies = team.GetBattingSplitStat(
                        BATTING_SACRIFICE_FLIES, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    database->MergeTreeAttachmentKind1(playerID, year, teamID, log);
                }

                // The season's batting and fielding.
                if (savesBatting == true) {
                    for (stat = 0; stat < NUM_BATTING_STATS; ++stat) {
                        int value = database->GetBattingStatByRow(stat, player, statLevel);
                        value += team.GetBattingStat(stat, i, STATS_THIS_GAME);
                        database->WriteAuxiliaryGroupIntByRow(stat, player, statLevel, value);
                    }
                    for (stat = 0; stat < NUM_BATTING_SPLIT_STATS; ++stat) {
                        for (split = 0; split < NUM_STAT_SPLITS; ++split) {
                            int value = database->GetBattingSplitStatByRow(stat, player, statLevel, split);
                            value += team.GetBattingSplitStat(stat, i, split, STATS_THIS_GAME);
                            database->WriteAuxiliaryGroupSubindexIntByRow(stat, player, statLevel,
                                                                          split, value);
                        }
                    }
                }
                for (stat = 0; stat < NUM_FIELDING_STATS; ++stat) {
                    int value = database->ReadAuxiliarySlotIntByRow(stat, player, statLevel);
                    value += team.GetFieldingStat(stat, i, STATS_THIS_GAME);
                    database->WriteAuxiliarySlotIntByRow(stat, player, statLevel, value);
                }

                // His career at bat.
                if (countsBatting == true) {
                    int games = database->ReadAuxiliaryTailIntByRow(CAREER_GAMES, player);
                    int atBats = database->ReadAuxiliaryTailIntByRow(CAREER_AT_BATS, player);
                    int hits = database->ReadAuxiliaryTailIntByRow(CAREER_HITS, player);
                    int homeRuns = database->ReadAuxiliaryTailIntByRow(CAREER_HOME_RUNS, player);
                    int runsBattedIn =
                        database->ReadAuxiliaryTailIntByRow(CAREER_RUNS_BATTED_IN, player);
                    int runs = database->ReadAuxiliaryTailIntByRow(CAREER_RUNS, player);
                    int steals = database->ReadAuxiliaryTailIntByRow(CAREER_STEALS, player);
                    int gameGames = team.GetBattingStat(BATTING_GAMES, i, STATS_THIS_GAME);
                    int gameAtBats = int(team.GetBattingSplitAverage(
                        BATTING_AT_BATS, i, ALL_STAT_SPLITS, STATS_THIS_GAME));
                    int gameHits = int(team.GetBattingSplitAverage(BATTING_HITS, i, ALL_STAT_SPLITS,
                                                                   STATS_THIS_GAME));
                    int gameHomeRuns = team.GetBattingSplitStat(BATTING_HOME_RUNS, i,
                                                                ALL_STAT_SPLITS, STATS_THIS_GAME);
                    int gameRunsBattedIn = team.GetBattingSplitStat(
                        BATTING_RUNS_BATTED_IN, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    int gameRuns = team.GetBattingStat(BATTING_RUNS, i, STATS_THIS_GAME);
                    int gameSteals = team.GetBattingStat(BATTING_STEALS, i, STATS_THIS_GAME);
                    games += gameGames;
                    atBats += gameAtBats;
                    hits += gameHits;
                    homeRuns += gameHomeRuns;
                    runsBattedIn += gameRunsBattedIn;
                    runs += gameRuns;
                    steals += gameSteals;
                    database->WriteAuxiliaryTailIntByRow(CAREER_GAMES, player, games);
                    database->WriteAuxiliaryTailIntByRow(CAREER_AT_BATS, player, atBats);
                    database->WriteAuxiliaryTailIntByRow(CAREER_HITS, player, hits);
                    database->WriteAuxiliaryTailIntByRow(CAREER_HOME_RUNS, player, homeRuns);
                    database->WriteAuxiliaryTailIntByRow(CAREER_RUNS_BATTED_IN, player,
                                                         runsBattedIn);
                    database->WriteAuxiliaryTailIntByRow(CAREER_RUNS, player, runs);
                    database->WriteAuxiliaryTailIntByRow(CAREER_STEALS, player, steals);
                }

                // A pitcher's year with this club.
                if (logsPitching == true) {
                    DatabaseTreeAttachmentPayload log;
                    MEM_clear(&log, sizeof(log));
                    log.mPitching.mGames = team.GetPitchingStat(PITCHING_GAMES, i, STATS_THIS_GAME);
                    log.mPitching.mStarts =
                        team.GetPitchingStat(PITCHING_STARTS, i, STATS_THIS_GAME);
                    log.mPitching.mInnings =
                        team.GetPitchingStat(PITCHING_INNINGS, i, STATS_THIS_GAME);
                    log.mPitching.mOuts = team.GetPitchingStat(PITCHING_OUTS, i, STATS_THIS_GAME);
                    log.mPitching.mHits = team.GetPitchingSplitAverage(
                        PITCHING_HITS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mPitching.mEarnedRuns =
                        team.GetPitchingStat(PITCHING_EARNED_RUNS, i, STATS_THIS_GAME);
                    log.mPitching.mWalks = team.GetPitchingSplitStat(
                        PITCHING_WALKS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mPitching.mStrikeouts = team.GetPitchingSplitStat(
                        PITCHING_STRIKEOUTS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mPitching.mHomeRuns = team.GetPitchingSplitStat(
                        PITCHING_HOME_RUNS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    log.mPitching.mWins = team.GetPitchingStat(PITCHING_WINS, i, STATS_THIS_GAME);
                    log.mPitching.mLosses =
                        team.GetPitchingStat(PITCHING_LOSSES, i, STATS_THIS_GAME);
                    log.mPitching.mSaves = team.GetPitchingStat(PITCHING_SAVES, i, STATS_THIS_GAME);
                    log.mPitching.mBlownSaves =
                        team.GetPitchingStat(PITCHING_BLOWN_SAVES, i, STATS_THIS_GAME);
                    database->MergeTreeAttachmentKind2(playerID, year, teamID, log);
                }

                // The season's pitching. Three outs make an inning.
                if (savesPitching == true) {
                    for (stat = 0; stat < NUM_PITCHING_STATS; ++stat) {
                        int before = database->GetPitchingStatByRow(stat, pitcher, statLevel);
                        int game = team.GetPitchingStat(stat, i, STATS_THIS_GAME);
                        if (stat == PITCHING_OUTS && before + game > 2) {
                            int outs = before + game;
                            int innings =
                                database->GetPitchingStatByRow(PITCHING_INNINGS, pitcher, statLevel);
                            database->WriteExtendedGroupIntByRow(PITCHING_INNINGS, pitcher,
                                                                 statLevel, innings + outs / 3);
                            database->WriteExtendedGroupIntByRow(PITCHING_OUTS, pitcher, statLevel,
                                                                 outs % 3);
                        } else {
                            database->WriteExtendedGroupIntByRow(stat, pitcher, statLevel,
                                                                 before + game);
                        }
                    }
                    for (stat = 0; stat < NUM_PITCHING_SPLIT_STATS; ++stat) {
                        for (split = 0; split < NUM_STAT_SPLITS; ++split) {
                            int value = database->GetPitchingSplitStatByRow(stat, pitcher, statLevel, split);
                            value += team.GetPitchingSplitStat(stat, i, split, STATS_THIS_GAME);
                            database->WriteExtendedGroupSubindexIntByRow(stat, pitcher, statLevel,
                                                                         split, value);
                        }
                    }
                }

                // His career as a pitcher.
                if (countsPitching == true) {
                    int games = database->ReadExtendedTailIntByRow(CAREER_PITCHER_GAMES, pitcher);
                    int innings = database->ReadExtendedTailIntByRow(CAREER_INNINGS, pitcher);
                    int outs = database->ReadExtendedTailIntByRow(CAREER_OUTS, pitcher);
                    int earnedRuns =
                        database->ReadExtendedTailIntByRow(CAREER_EARNED_RUNS, pitcher);
                    int wins = database->ReadExtendedTailIntByRow(CAREER_WINS, pitcher);
                    int losses = database->ReadExtendedTailIntByRow(CAREER_LOSSES, pitcher);
                    int saves = database->ReadExtendedTailIntByRow(CAREER_SAVES, pitcher);
                    int strikeouts =
                        database->ReadExtendedTailIntByRow(CAREER_PITCHER_STRIKEOUTS, pitcher);
                    int walks = database->ReadExtendedTailIntByRow(CAREER_PITCHER_WALKS, pitcher);
                    int gameGames = team.GetPitchingStat(PITCHING_GAMES, i, STATS_THIS_GAME);
                    int gameInnings = team.GetPitchingStat(PITCHING_INNINGS, i, STATS_THIS_GAME);
                    int gameOuts = team.GetPitchingStat(PITCHING_OUTS, i, STATS_THIS_GAME);
                    int gameEarnedRuns =
                        team.GetPitchingStat(PITCHING_EARNED_RUNS, i, STATS_THIS_GAME);
                    int gameWins = team.GetPitchingStat(PITCHING_WINS, i, STATS_THIS_GAME);
                    int gameLosses = team.GetPitchingStat(PITCHING_LOSSES, i, STATS_THIS_GAME);
                    int gameSaves = team.GetPitchingStat(PITCHING_SAVES, i, STATS_THIS_GAME);
                    int gameStrikeouts = team.GetPitchingSplitStat(
                        PITCHING_STRIKEOUTS, i, ALL_STAT_SPLITS, STATS_THIS_GAME);
                    int gameWalks = team.GetPitchingSplitStat(PITCHING_WALKS, i, ALL_STAT_SPLITS,
                                                              STATS_THIS_GAME);
                    games += gameGames;
                    earnedRuns += gameEarnedRuns;
                    wins += gameWins;
                    losses += gameLosses;
                    saves += gameSaves;
                    strikeouts += gameStrikeouts;
                    walks += gameWalks;
                    int totalOuts = outs + gameOuts;
                    int totalInnings = innings + gameInnings + totalOuts / 3;
                    totalOuts %= 3;
                    database->WriteExtendedTailIntByRow(CAREER_PITCHER_GAMES, pitcher, games);
                    database->WriteExtendedTailIntByRow(CAREER_INNINGS, pitcher, totalInnings);
                    database->WriteExtendedTailIntByRow(CAREER_OUTS, pitcher, totalOuts);
                    database->WriteExtendedTailIntByRow(CAREER_EARNED_RUNS, pitcher, earnedRuns);
                    database->WriteExtendedTailIntByRow(CAREER_WINS, pitcher, wins);
                    database->WriteExtendedTailIntByRow(CAREER_LOSSES, pitcher, losses);
                    database->WriteExtendedTailIntByRow(CAREER_SAVES, pitcher, saves);
                    database->WriteExtendedTailIntByRow(CAREER_PITCHER_STRIKEOUTS, pitcher,
                                                        strikeouts);
                    database->WriteExtendedTailIntByRow(CAREER_PITCHER_WALKS, pitcher, walks);
                }
                if (isPitcher == true)
                    database->WriteExtendedIntByRow(
                        PITCHATTRIB_CURRENT_STAMINA_NL, pitcher,
                        team.mPlayers.mPitcherRatings.ReadInt(PITCHATTRIB_CURRENT_STAMINA_NL, i));
                SaveFatigue(&team, i, player);
            }
        }
    }
}

// Copies the injuries players came out of the game with to the database.
void cBackend::SaveInjuries()
{
    cDatabaseTableManager* database = gDatabase;
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        unsigned int count = team.mRosterCount;
        for (unsigned char i = 0; i < count; ++i) {
            int injury = team.mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_INJURYTYPE, i);
            int days = team.mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_INJURYDURATION, i);
            if (injury != 0 && injury != INJURY_SUSPENDED && days > 0) {
                int row = database->GetPlayerRow(team.mPlayers.mEntries[i].mPlayerID);
                database->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, row, injury);
                database->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, row, days);
            }
        }
    }
}

// Takes a game off the suspensions of both clubs' players.
void cBackend::AgeInjuries()
{
    cDatabaseTableManager* database = gDatabase;
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        unsigned int teamID = team.mRecord.mKey;
        unsigned int count = database->CountTeamPlayers(teamID);
        for (unsigned char i = 0; i < count; ++i) {
            int row = database->GetPlayerRow(database->GetTeamPlayer(teamID, i));
            if (database->ReadAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, row) == INJURY_SUSPENDED)
                database->WriteAuxiliaryIntByRow(
                    PLAYERATTRIB_INJURYDURATION, row,
                    database->ReadAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, row) - 1);
        }
    }
}

// A player tires for each position he played today, by his share of the innings he can stand
// there, which grows with his durability. Fatigue is kept in sixteenths of a point.
void cBackend::SaveFatigue(cInGameTeam* team, int rosterIndex, int row)
{
    // The innings at each position that tire a player by one point, for the least and the most durable.
    static const float inningsLimits[NUM_LINEUP_POSITIONS][2] = {
        {1.5f, 3.0f}, {1.5f, 3.5f}, {3.5f, 6.0f}, {2.5f, 5.0f}, {3.0f, 5.5f},
        {2.5f, 5.0f}, {3.5f, 6.0f}, {3.5f, 6.0f}, {3.5f, 6.0f}, {6.0f, 9.0f}};
    float durability = ReadNormalizedDatabaseField(&team->mPlayers.mPlayerRatings,
                                                   PLAYERATTRIB_DURABILITY, rosterIndex);
    float scale = CLAMP((durability - 0.4f) / (0.99f - 0.4f), 0.0f, 1.0f);
    float fatigue = 0.0f;
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        int innings = team->mPlayers.mEntries[rosterIndex].mPositionsPlayed[position];
        if (innings > 0) {
            float range = inningsLimits[position][1] - inningsLimits[position][0];
            float limit = inningsLimits[position][0] + range * scale;
            float share = innings / limit;
            fatigue += share;
        }
    }
    cDatabaseTableManager* database = gDatabase;
    float before = database->ReadAuxiliaryIntByRow(PLAYERATTRIB_PLAYEDTODAY, row) * 0.0625f;
    float after = before + fatigue;
    database->WriteAuxiliaryIntByRow(PLAYERATTRIB_PLAYEDTODAY, row, int(after * 16.0f));
}

// Whether the club at side may take its pitcher out. He has to face a batter first, unless he is
// hurt, thrown out or no pitcher, or his club is at bat. A starter may also go before the first
// pitch of a single game.
bool cBackend::CanChangePitcher(int side)
{
    bool canChange = false;
    if (!IsGameOver()) {
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        unsigned char pitcher = team.mLineup.mPositions[POSITION_PITCHER];
        int primary = team.GetPrimaryPosition(pitcher);
        int secondary = team.GetSecondaryPosition(pitcher);
        int battersFaced = team.GetPitchingSplitStat(PITCHING_BATTERS_FACED, pitcher,
                                                     ALL_STAT_SPLITS, STATS_THIS_GAME);
        cInGameState* state = mGame.GetState();
        if (!CanPlayPosition(POSITION_PITCHER, primary, secondary) || battersFaced > 0
            || team.GetPlayerStatus(pitcher) == ROSTER_INJURED
            || team.GetPlayerStatus(pitcher) == ROSTER_EJECTED
            || (team.mPitchersUsedCount > 1 && state && state->GetBattingSide() == side))
            canChange = true;
        else if (mSettings->GetGameMode() == GAMEMODE_PLAYNOW && team.mPitchersUsedCount <= 1
                 && battersFaced <= 0 && mGame.GetState()->GetStrikes() <= 0
                 && mGame.GetState()->GetBalls() <= 0)
            canChange = true;
    }
    return canChange;
}

// Whether the side at bat is done.
int cBackend::IsHalfInningOver()
{
    int over = 0;
    if (mGame.GetState()->GetOuts() >= 3 || IsGameOver() == 1)
        over = 1;
    return over;
}

// Whether the game is decided: the last scheduled inning or a later one has been played with one
// club ahead, or the home club has taken the lead in it.
int cBackend::IsGameOver()
{
    int lastInning = mGame.GetState()->GetInning() >= mSettings->mInningLimit - 1;
    int homeMayWin = mGame.GetState()->mState.mBattingSide == TEAM_HOME
        || mGame.GetState()->GetOuts() >= 3;
    int inningOver = mGame.GetState()->mState.mBattingSide == TEAM_HOME
        && mGame.GetState()->GetOuts() >= 3;
    int homeRuns = mGame.GetState()->mTeams[TEAM_HOME].GetRuns();
    int awayRuns = mGame.GetState()->mTeams[TEAM_AWAY].GetRuns();
    int over = 0;
    if (lastInning == 1) {
        if (inningOver == 1) {
            if (homeRuns != awayRuns)
                over = 1;
        } else if (homeMayWin == 1 && homeRuns > awayRuns) {
            over = 1;
        }
    }
    return over;
}

// Whether anything has happened in the game yet.
int cBackend::IsUnderWay() const
{
    if (mGame.GetState()->GetInning() > 0 || mGame.GetState()->mState.mBattingSide == TEAM_HOME
        || mGame.GetState()->mTeams[TEAM_AWAY].GetRuns() > 0
        || mGame.GetState()->mTeams[TEAM_HOME].GetRuns() > 0 || mGame.GetState()->GetOuts() > 0
        || mGame.GetState()->GetBalls() > 0 || mGame.GetState()->GetStrikes() > 0
        || mGame.GetState()->GetBaseRunner(BASE_FIRST)->mRosterIndex != NO_ROSTER_INDEX
        || mGame.GetState()->GetBaseRunner(BASE_SECOND)->mRosterIndex != NO_ROSTER_INDEX
        || mGame.GetState()->GetBaseRunner(BASE_THIRD)->mRosterIndex != NO_ROSTER_INDEX)
        return 1;
    return 0;
}

// Takes back the mark that the game has ended.
void cBackend::ClearGameOver()
{
    mGameOver = 0;
}

// A player's overall rating as he is in this game.
float cBackend::GetPlayerOverall(int playerID)
{
    return ::GetPlayerOverall(playerID, this);
}

// Forgets the last plate appearance, and that the game has started or ended.
void cBackend::ClearPlay()
{
    mErrorMade = 0;
    mErrorPosition = -1;
    mTriedThirdBase = 0;
    mTriedSecondBase = 0;
    mGameOver = 0;
    mGameStarted = 0;
}

// A player is hurt: he misses a number of days between the event's two limits and cannot return.
void cBackend::OnInjury(cInjuryEvent* event)
{
    int side = event->mSide;
    int playerID = event->mPlayerId;
    if (mGame.GetState()->mTeams[side].mInjuriesLeft) {
        int range = event->mMaxDays - event->mMinDays;
        int minDays = event->mMinDays;
        int injury = event->mInjury;
        int days;
        if (range > 0)
#line 1216 "C:/mvp2004/source/common/database/ingamedata/backend.cpp"
            days = minDays + mRandom.Random(range, __FILE__, __LINE__);
        else
            days = minDays;
        int index = mGame.GetState()->mTeams[side].FindRosterIndex(playerID, 1);
        unsigned char row = index;
        mGame.GetState()->mTeams[side].mPlayers.mPlayerRatings.WriteInt(PLAYERATTRIB_INJURYTYPE, row, injury);
        mGame.GetState()->mTeams[side].mPlayers.mPlayerRatings.WriteInt(PLAYERATTRIB_INJURYDURATION, row,
                                                                       days);
        mGame.GetState()->mTeams[side].SetPlayerStatus(row, ROSTER_INJURED);
        --mGame.GetState()->mTeams[side].mInjuriesLeft;
    }
}

// A player is thrown out of the game, if his club has somebody to replace him.
void cBackend::OnEjection(cEjectionEvent* event)
{
    cInGameTeam& team = mGame.GetState()->mTeams[event->mSide];
    unsigned char row = team.FindRosterIndex(event->mPlayerID, 1);
    int canReplace;
    if (team.IsPitcher(row) == 1)
        canReplace = team.HasReliever();
    else
        canReplace = team.HasBenchPlayer();
    if (canReplace) {
        team.SetPlayerStatus(row, ROSTER_EJECTED);
        if (!team.HasBenchAndBullpen())
            team.mInjuriesLeft = 0;
    }
}

// An out: the pitcher gets it, and the way it was made decides the rest of the scoring.
void cBackend::OnRunnerOut(cRunnerOutEvent* event)
{
    if (event) {
        cInGameState* state = mGame.GetState();
        bool battingSide = state->GetBattingSide();
        int fieldingSide = state->GetFieldingSide();
        cInGameTeam& batting = state->mTeams[battingSide];
        cInGameTeam& fielding = state->mTeams[fieldingSide];
        unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
        unsigned char batter = batting.GetCurrentBatterIndex();
        int bats = batting.GetBattingHand(batter);
        int throws = fielding.GetThrowingHand(pitcher);
        int battingSplit = BatsRight(throws, bats);
        int pitchingSplit = bats == HAND_RIGHT;
        if (bats == HAND_BOTH)
            pitchingSplit = 1;
        fielding.AddPitcherOut(pitcher);
        int result = PLAY_NONE;
        int log = 1;
        state->mState.mOuts = mGame.GetState()->mState.mOuts + 1;
        if (event->mKind == OUT_PICKED_OFF) {
            log = 0;
            fielding.AddPitchingStat(PITCHING_PICKOFFS, pitcher);
            AddCaughtStealing(event);
            cPitchReleasedEvent pitch;
            pitch.Set(MakeCoord2(0.0f, 0.0f), 0, 0.0f, 0.0f, 0.0f, 0, 0);
            OnPitchReleased(&pitch);
        } else if (event->mKind == OUT_TAGGED) {
            if (event->mBatterOut == 1)
                AddPlateAppearance();
            if (event->mBase == BASE_HOME
                && (state->GetBaseRunner(BASE_FIRST)->mRosterIndex == NO_ROSTER_INDEX
                    || state->GetBaseRunner(BASE_SECOND)->mRosterIndex == NO_ROSTER_INDEX
                    || state->GetBaseRunner(BASE_THIRD)->mRosterIndex == NO_ROSTER_INDEX)) {
                if (event->mThrowerIndex != NO_ROSTER_INDEX)
                    ++fielding.mPlayers.mEntries[event->mThrowerIndex].mRunnersThrownOutAtHome;
                else if (event->mFielderIndex != NO_ROSTER_INDEX)
                    ++fielding.mPlayers.mEntries[event->mFielderIndex].mRunnersThrownOutAtHome;
            }
            mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FAIR);
        } else if (event->mKind == OUT_CAUGHT_STEALING) {
            log = 0;
            AddCaughtStealing(event);
        } else if (event->mKind == OUT_AT_BASE) {
            cInGameTeam& team = mGame.GetState()->mTeams[battingSide];
            if (event->mRunnerIndex == team.GetCurrentBatterIndex()) {
                AddPlateAppearance();
                result = PLAY_GROUNDOUT;
            } else {
                result = PLAY_FIELDERS_CHOICE;
            }
            mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FAIR);
        } else if (event->mKind == OUT_FLY) {
            result = PLAY_FLYBALL;
            mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FAIR);
            AddPlateAppearance();
        } else if (event->mKind == OUT_STRIKEOUT) {
            mConditions->mPitchLog->SetPitchResult(PITCH_STRIKE);
            result = PLAY_STRIKEOUT;
            AddPlateAppearance();
            batting.AddBattingSplitStat(BATTING_STRIKEOUTS, batter, battingSplit);
            CheckBattingRecord(batter, RECORD_SEASON_STRIKEOUTS);
            fielding.AddPitchingSplitStat(PITCHING_STRIKEOUTS, pitcher, pitchingSplit);
            CheckPitchingRecord(pitcher, RECORD_CAREER_PITCHER_STRIKEOUTS);
            CheckPitchingRecord(pitcher, RECORD_SEASON_PITCHER_STRIKEOUTS);
            fielding.AddFieldingStat(
                FIELDING_PUT_OUTS,
                mGame.GetState()->mTeams[fieldingSide].mLineup.mPositions[POSITION_CATCHER]);
        } else if (event->mKind == OUT_INFIELD_FLY) {
            result = PLAY_FLYBALL;
            AddPlateAppearance();
            mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FAIR);
        } else if (event->mKind == OUT_UMPIRE_RULING) {
            result = PLAY_UMPIRE_RULING;
            AddPlateAppearance();
            mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FAIR);
        }
        if (log == 1) {
            mConditions->mPitchLog->SetPlayResult(result);
            mConditions->mPitchLog->OnPitchDone();
        }
    }
}

// Saves the state that Restart goes back to and opens both clubs' statistics for the game.
void cBackend::OnStartOfGame()
{
    mGame.GetState()->SaveSnapshot();
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        if (team.mRecord.mKey)
            team.StartGame(mSettings->mSceneType, mSettings->mGameMode);
    }
    if (mSettings->mSceneType != kSceneTypeBattingMinigame
        && mSettings->mSceneType != kSceneTypePitchingMinigame
        && mSettings->mSceneType != kSceneTypeHomeRunShowdown
        && mSettings->mInningLimit < 9)
        mConditions->mShortGame = 1;
    mGameStarted = 1;
}

// Clears the bases and the count, and announces the top of an inning.
void cBackend::OnStartOfHalfInning(cStartOfHalfInningEvent* event)
{
    mGame.GetState()->ClearBaseRunner(BASE_FIRST);
    mGame.GetState()->ClearBaseRunner(BASE_SECOND);
    mGame.GetState()->ClearBaseRunner(BASE_THIRD);
    mGame.GetState()->ResetCount();
    mGame.GetState()->mState.mOuts = 0;
    if (mGame.GetState()->mState.mBattingSide == TEAM_AWAY)
        RaiseEvent(event->mSource, BASEBALLEVENT_START_OF_INNING, 0, 0, 0);
}

// The play is over: the log may take the next pitch into its history.
void cBackend::OnEndOfPlay()
{
    mConditions->mPitchLog->OnEndOfPlay();
}

// Credits the fielders with the half-inning and sends the other club to bat.
void cBackend::OnEndOfHalfInning(cEndOfHalfInningEvent* event)
{
    mGame.GetState()->ClearBaseRunner(BASE_FIRST);
    mGame.GetState()->ClearBaseRunner(BASE_SECOND);
    mGame.GetState()->ClearBaseRunner(BASE_THIRD);
    cInGameTeam& team = mGame.GetState()->mTeams[mGame.GetState()->mState.GetFieldingSide()];
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        unsigned char row = team.mLineup.mPositions[position];
        if (row != NO_ROSTER_INDEX)
            ++team.mPlayers.mEntries[row].mPositionsPlayed[position];
    }
    if (!IsGameOver()) {
        mGame.GetState()->ResetCount();
        mGame.GetState()->mState.mOuts = 0;
        if (mGame.GetState()->mState.GetFieldingSide() == 1) {
            RaiseEvent(event->mSource, BASEBALLEVENT_END_OF_INNING, 0, 0, 0);
            mGame.GetState()->mState.mBattingSide = TEAM_AWAY;
        } else {
            mGame.GetState()->mState.mBattingSide = TEAM_HOME;
        }
    }
}

// Moves on to the next inning, unless the game is decided.
void cBackend::OnEndOfInning()
{
    if (!IsGameOver())
        ++mGame.GetState()->mState.mInning;
}

// Settles what only the final score decides: starts, complete games, shutouts, wins, losses, saves
// and blown saves.
void cBackend::OnEndOfGame()
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        int otherSide = side == TEAM_HOME;
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        cInGameTeam& opponent = mGame.GetState()->mTeams[otherSide];
        if (team.mPitchersUsedCount == 1) {
            int row = team.FindRosterIndex(team.mPitchersUsed[0].mPlayerID, 1);
            team.SetPitchingStat(PITCHING_STARTS, row, 1, STATS_THIS_GAME);
            CheckPitchingRecord(row, RECORD_SEASON_STARTS);
            team.AddPitchingStat(PITCHING_COMPLETE_GAMES, row);
            CheckPitchingRecord(row, RECORD_SEASON_COMPLETE_GAMES);
            if (opponent.GetRuns() == 0) {
                team.AddPitchingStat(PITCHING_SHUTOUTS, row);
                CheckPitchingRecord(row, RECORD_SEASON_SHUTOUTS);
            }
            if (team.GetRuns() > opponent.GetRuns()) {
                team.AddPitchingStat(PITCHING_WINS, row);
                CheckPitchingRecord(row, RECORD_CAREER_WINS);
                CheckPitchingRecord(row, RECORD_SEASON_WINS);
            } else {
                team.AddPitchingStat(PITCHING_LOSSES, row);
            }
            if (team.GetPitchingStat(PITCHING_GAMES, row, STATS_THIS_GAME) == 0) {
                team.SetPitchingStat(PITCHING_GAMES, row, 1, STATS_THIS_GAME);
                CheckPitchingRecord(row, RECORD_CAREER_PITCHER_GAMES);
                CheckPitchingRecord(row, RECORD_SEASON_PITCHER_GAMES);
            }
        } else {
            if (team.GetRuns() > opponent.GetRuns()) {
                int winnerID = mGame.GetWinningPitcherID();
                int row = team.FindRosterIndex(winnerID, 1);
                cInGamePitcherLine* pitchers = team.mPitchersUsed;
                // A starter needs five innings for the win.
                if (winnerID == pitchers[0].mPlayerID && mSettings->mInningLimit == 9
                    && team.GetPitchingStat(PITCHING_INNINGS, row, STATS_THIS_GAME) < 5) {
                    int relieverID = pitchers[1].mPlayerID;
                    if (relieverID) {
                        mGame.SetWinningPitcherID(relieverID);
                        row = team.FindRosterIndex(relieverID, 1);
                    }
                }
                team.AddPitchingStat(PITCHING_WINS, row);
            } else {
                int row = team.FindRosterIndex(mGame.GetLosingPitcherID(), 1);
                team.AddPitchingStat(PITCHING_LOSSES, row);
            }
            unsigned char count = mGame.GetState()->mTeams[side].mPitchersUsedCount;
            for (unsigned char i = 0; i < count; ++i) {
                int row = team.FindRosterIndex(team.mPitchersUsed[i].mPlayerID, 1);
                if (team.GetPitchingStat(PITCHING_GAMES, row, STATS_THIS_GAME) == 0) {
                    team.SetPitchingStat(PITCHING_GAMES, row, 1, STATS_THIS_GAME);
                    CheckPitchingRecord(row, RECORD_CAREER_PITCHER_GAMES);
                    CheckPitchingRecord(row, RECORD_SEASON_PITCHER_GAMES);
                }
                if (team.GetBattingStat(BATTING_GAMES, row, STATS_THIS_GAME) == 0)
                    team.SetBattingStat(BATTING_GAMES, row, 1, STATS_THIS_GAME);
                if (i == 0) {
                    team.AddPitchingStat(PITCHING_STARTS, row);
                    CheckPitchingRecord(row, RECORD_SEASON_STARTS);
                }
            }
            if (count != 1) {
                unsigned char last = count - 1;
                int playerID = team.mPitchersUsed[last].mPlayerID;
                int row = team.FindRosterIndex(playerID, 1);
                int runnersOnBase = team.mPitchersUsed[last].mRunnersOnBase;
                int lead = team.mPitchersUsed[(unsigned char)(last - 1)].mLead;
                int innings = team.GetPitchingStat(PITCHING_INNINGS, row, STATS_THIS_GAME);
                int runs = team.GetRuns();
                int opponentRuns = opponent.GetRuns();
                if (lead > 0
                    && ((lead <= 3 && innings > 0) || (lead >= 1 && lead <= 2)
                        || lead - runnersOnBase < 2 || innings > 2)) {
                    if (runs > opponentRuns && playerID != mGame.GetWinningPitcherID()) {
                        team.AddPitchingStat(PITCHING_SAVES, row);
                        CheckPitchingRecord(row, RECORD_CAREER_SAVES);
                        CheckPitchingRecord(row, RECORD_SEASON_SAVES);
                    } else {
                        team.AddPitchingStat(PITCHING_BLOWN_SAVES, row);
                    }
                }
            }
        }
    }
    mGameOver = 1;
}

// A runner steals a base.
void cBackend::OnStolenBase(cStolenBaseEvent* event)
{
    cInGameTeam& team = mGame.GetState()->mTeams[mGame.GetState()->GetBattingSide()];
    unsigned char runner = event->mRunnerIndex;
    team.AddBattingStat(BATTING_STEALS, runner);
    if (event->mBase == BASE_HOME)
        ++team.mPlayers.mEntries[runner].mStealsOfHome;
    CheckBattingRecord(runner, RECORD_SEASON_STEALS);
    CheckBattingRecord(runner, RECORD_CAREER_STEALS);
}

// A run scores. It is charged to the pitcher who let the runner on, earned or not, and credited to
// the runner and to the batter who drove him in. A run that ties the game makes new pitchers of
// record.
void cBackend::OnRunnerScores(cRunnerScoresEvent* event)
{
    cInGameState* state = mGame.GetState();
    int side = event->mSide;
    int fieldingSide = side == TEAM_HOME;
    cInGameTeam& batting = state->mTeams[side];
    cInGameTeam& fielding = state->mTeams[fieldingSide];
    unsigned char runner = event->mRunnerIndex;
    unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int found = 0;
    unsigned int base = BASE_FIRST;
    for (base = BASE_FIRST; base < BASE_HOME && !found; ++base) {
        if (state->GetBaseRunner(FieldBase(base))->mRosterIndex == runner) {
            found = 1;
            unsigned char charged = state->GetBaseRunner(FieldBase(base))->mPitcherIndex;
            if (batting.GetRuns() == fielding.GetRuns()) {
                unsigned char last = batting.mPitchersUsedCount - 1;
                mGame.SetPitchersOfRecord(batting.mPitchersUsed[last].mPlayerID,
                                          fielding.mPlayers.mEntries[charged].mPlayerID);
            }
            if (state->GetBaseRunner(FieldBase(base))->mEarned == 1 && charged != NO_ROSTER_INDEX)
                AddPitchingStat(fieldingSide, PITCHING_EARNED_RUNS, charged);
            AddPitchingStat(fieldingSide, PITCHING_RUNS, charged);
        }
    }
    if (!found) {
        if (!event->mUnearned)
            AddPitchingStat(fieldingSide, PITCHING_EARNED_RUNS, pitcher);
        AddPitchingStat(fieldingSide, PITCHING_RUNS, pitcher);
        if (batting.GetRuns() == fielding.GetRuns()) {
            unsigned char last = batting.mPitchersUsedCount - 1;
            int winnerID = batting.mPitchersUsed[last].mPlayerID;
            int loserID = fielding.GetPlayerAtPosition(POSITION_PITCHER);
            mGame.SetPitchersOfRecord(winnerID, loserID);
        }
    }
    if (event->mBattedIn == 1) {
        batting.AddBattingSplitStat(BATTING_RUNS_BATTED_IN, batter,
                                    fielding.GetThrowingHand(pitcher) == HAND_RIGHT);
        CheckBattingRecord(batter, RECORD_SEASON_RUNS_BATTED_IN);
        CheckBattingRecord(batter, RECORD_CAREER_RUNS_BATTED_IN);
    }
    batting.AddBattingStat(BATTING_RUNS, runner);
    batting.AddRun(mGame.GetState()->GetInning());
    CheckBattingRecord(runner, RECORD_SEASON_RUNS);
    CheckBattingRecord(runner, RECORD_CAREER_RUNS);
}

// Notes the state of the game that the new pitcher takes over.
void cBackend::OnNewPitcher(cGameEvent* event)
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    cInGameTeam& fielding = state->mTeams[!battingSide];
    cInGameTeam& batting = state->mTeams[battingSide];
    int runnersOnBase = 0;
    for (unsigned int base = BASE_FIRST; base < BASE_HOME; ++base) {
        if (state->GetBaseRunner(FieldBase(base))->mRosterIndex != NO_ROSTER_INDEX)
            ++runnersOnBase;
    }
    fielding.ChangePitcher(fielding.GetPlayerAtPosition(POSITION_PITCHER), fielding.GetRuns(),
                           batting.GetRuns(), mGame.GetState()->mState.mInning, runnersOnBase);
}

// Clears what the last plate appearance left and starts the next in the log.
void cBackend::OnNewBatter(cNewBatterEvent* event)
{
    cInGameState* state = mGame.GetState();
    mErrorMade = 0;
    mTriedThirdBase = 0;
    mTriedSecondBase = 0;
    mErrorPosition = -1;
    cInGameTeam& team = state->mTeams[state->GetBattingSide()];
    int playerID = team.GetCurrentBatterID();
    if (mConditions->mPitchLog)
        mConditions->mPitchLog->OnNewBatter(playerID);
}

// What the batter made of the ball he put in play: his hit, or how else he reached base.
void cBackend::OnHitResult(cHitResultEvent* event)
{
    int hit = event->mResult;
    if (hit == HIT_NONE) {
        AddPlateAppearance();
        return;
    }
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    cInGameTeam& batting = state->mTeams[battingSide];
    cInGameTeam& fielding = state->mTeams[!battingSide];
    unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int bats = batting.GetBattingHand(batter);
    int throws = fielding.GetThrowingHand(pitcher);
    int battingSplit = throws == HAND_RIGHT;
    int pitchingSplit = BatsRight(throws, bats);
    if (hit != HIT_DOUBLE_PLAY)
        AddPlateAppearance();
    int result = PLAY_NONE;
    switch (hit) {
    case HIT_SINGLE:
        result = PLAY_SINGLE;
        batting.AddBattingSplitStat(BATTING_SINGLES, batter, battingSplit);
        fielding.AddPitchingSplitStat(PITCHING_SINGLES, pitcher, pitchingSplit);
        break;
    case HIT_DOUBLE:
    case HIT_GROUND_RULE_DOUBLE:
        result = PLAY_DOUBLE;
        batting.AddBattingSplitStat(BATTING_DOUBLES, batter, battingSplit);
        CheckBattingRecord(batter, RECORD_SEASON_DOUBLES);
        fielding.AddPitchingSplitStat(PITCHING_DOUBLES, pitcher, pitchingSplit);
        break;
    case HIT_TRIPLE:
        result = PLAY_TRIPLE;
        batting.AddBattingSplitStat(BATTING_TRIPLES, batter, battingSplit);
        CheckBattingRecord(batter, RECORD_SEASON_TRIPLES);
        fielding.AddPitchingSplitStat(PITCHING_TRIPLES, pitcher, pitchingSplit);
        break;
    case HIT_HOME_RUN:
    case HIT_INSIDE_THE_PARK_HOME_RUN:
        result = PLAY_HOME_RUN;
        batting.AddBattingSplitStat(BATTING_HOME_RUNS, batter, battingSplit);
        fielding.AddPitchingSplitStat(PITCHING_HOME_RUNS, pitcher, pitchingSplit);
        CheckBattingRecord(batter, RECORD_SEASON_HOME_RUNS);
        CheckBattingRecord(batter, RECORD_CAREER_HOME_RUNS);
        CheckBattingRecord(batter, RECORD_CAREER_HOME_RUNS_MILESTONE);
        if (state->GetBaseRunner(BASE_FIRST)->mRosterIndex != NO_ROSTER_INDEX
            && state->GetBaseRunner(BASE_SECOND)->mRosterIndex != NO_ROSTER_INDEX
            && state->GetBaseRunner(BASE_THIRD)->mRosterIndex != NO_ROSTER_INDEX)
            ++batting.mPlayers.mEntries[batter].mGrandSlams;
        if (hit == HIT_INSIDE_THE_PARK_HOME_RUN)
            ++batting.mPlayers.mEntries[batter].mInsideTheParkHomeRuns;
        break;
    case HIT_FIELDERS_CHOICE:
        result = PLAY_FIELDERS_CHOICE;
        break;
    case HIT_DOUBLE_PLAY:
        result = PLAY_DOUBLE_PLAY;
        break;
    case HIT_ERROR:
        for (FieldBase base = BASE_FIRST; base < BASE_HOME; ++base) {
            cInGameBaseRunner* runner = state->GetBaseRunner(base);
            if (runner->mRosterIndex != NO_ROSTER_INDEX)
                runner->Set(runner->mRosterIndex, runner->mPitcherIndex, 0);
        }
        result = PLAY_ERROR;
        break;
    }
    CheckBattingRecord(batter, RECORD_SEASON_HITS);
    CheckBattingRecord(batter, RECORD_CAREER_HITS);
    CheckBattingRecord(batter, RECORD_CAREER_HITS_MILESTONE);
    mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FAIR);
    mConditions->mPitchLog->SetPlayResult(result);
    mConditions->mPitchLog->OnPitchDone();
}

// The batter is given first base, by four balls, on purpose, or because the pitch hit him.
void cBackend::OnWalk(cWalkEvent* event)
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    cInGameTeam& batting = state->mTeams[battingSide];
    cInGameTeam& fielding = state->mTeams[!battingSide];
    unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int throws = fielding.GetThrowingHand(pitcher);
    int bats = batting.GetBattingHand(batter);
    int battingSplit = throws == HAND_RIGHT;
    int pitchingSplit = BatsRight(throws, bats);
    AddPlateAppearance();
    if (event->mHitByPitch == 1) {
        AddHitByPitch();
        return;
    }
    mConditions->mPitchLog->SetPitchResult(PITCH_BALL);
    if (event->mIntentional == 1) {
        batting.AddBattingSplitStat(BATTING_INTENTIONAL_WALKS, batter, battingSplit);
        fielding.AddPitchingSplitStat(PITCHING_INTENTIONAL_WALKS, pitcher, pitchingSplit);
        mConditions->mPitchLog->SetPlayResult(PLAY_INTENTIONAL_WALK);
    } else {
        mConditions->mPitchLog->SetPlayResult(PLAY_WALK);
    }
    mConditions->mPitchLog->OnPitchDone();
    batting.AddBattingSplitStat(BATTING_WALKS, batter, battingSplit);
    CheckBattingRecord(batter, RECORD_SEASON_WALKS);
    fielding.AddPitchingSplitStat(PITCHING_WALKS, pitcher, pitchingSplit);
    CheckPitchingRecord(pitcher, RECORD_CAREER_PITCHER_WALKS);
    CheckPitchingRecord(pitcher, RECORD_SEASON_PITCHER_WALKS);
}

// The bat has met the ball. Nothing is scored until the play ends.
void cBackend::OnHit()
{
}

// Logs the pitch with who threw it and who is at bat.
void cBackend::OnPitchReleased(cPitchReleasedEvent* event)
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    cInGameTeam& batting = state->mTeams[battingSide];
    cInGameTeam& fielding = state->mTeams[!battingSide];
    int pitcherID = fielding.GetPlayerAtPosition(POSITION_PITCHER);
    int batterID = batting.GetCurrentBatterID();
    mConditions->mPitchLog->OnPitchReleased(battingSide, pitcherID, batterID, event);
}

// A foul ball is a strike until there are two.
void cBackend::OnFoul()
{
    mConditions->mPitchLog->SetPitchResult(PITCH_CONTACT_FOUL);
    mConditions->mPitchLog->OnPitchDone();
    int strikes = mGame.GetState()->GetStrikes();
    mGame.GetState()->AddFoul();
    if (strikes < 2)
        mGame.GetState()->mState.mStrikes = strikes + 1;
    else
        mGame.GetState()->AddTwoStrikeFoul();
}

// A ball. The log leaves out one thrown wide on purpose.
void cBackend::OnBall(cBallEvent* event)
{
    if (event && !event->mIntentional) {
        mConditions->mPitchLog->SetPitchResult(PITCH_BALL);
        mConditions->mPitchLog->OnPitchDone();
    } else {
        mConditions->mPitchLog->SkipPitch();
    }
    ++mGame.GetState()->mState.mBalls;
}

// A strike, called or swung at.
void cBackend::OnStrike()
{
    mConditions->mPitchLog->SetPitchResult(PITCH_STRIKE);
    if (mGame.GetState()->GetStrikes() == *gStrikesForOut)
        mConditions->mPitchLog->SetPlayResult(PLAY_STRIKEOUT);
    mConditions->mPitchLog->OnPitchDone();
    ++mGame.GetState()->mState.mStrikes;
}

// Counts and logs a batter hit by a pitch.
void cBackend::AddHitByPitch()
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    int fieldingSide = state->GetFieldingSide();
    cInGameTeam& batting = state->mTeams[battingSide];
    cInGameTeam& fielding = state->mTeams[fieldingSide];
    unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int battingSplit = fielding.GetThrowingHand(pitcher) == HAND_RIGHT;
    int bats = batting.GetBattingHand(batter);
    int pitchingSplit = bats == HAND_RIGHT;
    if (bats == HAND_BOTH)
        pitchingSplit = 1;
    fielding.AddPitchingSplitStat(PITCHING_HIT_BATTERS, pitcher, pitchingSplit);
    batting.AddBattingSplitStat(BATTING_HIT_BY_PITCH, batter, battingSplit);
    mConditions->mPitchLog->SetPitchResult(PITCH_BALL);
    mConditions->mPitchLog->SetPlayResult(PLAY_HIT_BY_PITCH);
    mConditions->mPitchLog->OnPitchDone();
}

// Credits the fielder who made the out.
void cBackend::OnPutOut(cPutOutEvent* event)
{
    cInGameTeam& team = mGame.GetState()->mTeams[mGame.GetState()->mState.GetFieldingSide()];
    team.AddFieldingStat(FIELDING_PUT_OUTS, team.mLineup.mPositions[event->mFielder]);
}

// An error counts against the fielder and as a plate appearance for the batter.
void cBackend::OnError(cErrorEvent* event)
{
    AddPlateAppearance();
    mErrorMade = 1;
    int position = event->mFielder;
    mErrorPosition = position;
    cInGameTeam& team = mGame.GetState()->mTeams[!mGame.GetState()->GetBattingSide()];
    team.AddFieldingStat(FIELDING_ERRORS, team.mLineup.mPositions[position]);
}

// Credits a fielder who threw to the one who made the out.
void cBackend::OnAssist(cAssistEvent* event)
{
    unsigned int position = event->mFielder;
    int side = !mGame.GetState()->GetBattingSide();
    if (position < NUM_LINEUP_POSITIONS) {
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        team.AddFieldingStat(FIELDING_ASSISTS, team.mLineup.mPositions[position]);
    }
}

// A player enters the game. It counts once as a game played.
void cBackend::OnGames(cPlayerGamesEvent* event)
{
    cInGameTeam& team = mGame.GetState()->mTeams[event->mSide];
    unsigned char row = team.FindRosterIndex(event->mPlayerID, 1);
    if (!team.GetBattingStat(BATTING_GAMES, row, STATS_THIS_GAME))
        team.SetBattingStat(BATTING_GAMES, row, 1, STATS_THIS_GAME);
}

// Counts a failed steal for the runner.
void cBackend::AddCaughtStealing(cRunnerOutEvent* event)
{
    cInGameState* state = mGame.GetState();
    cInGameTeam& team = state->mTeams[state->GetBattingSide()];
    team.AddBattingStat(BATTING_CAUGHT_STEALING, event->mRunnerIndex);
}

// Credits the pitcher with the runner he picked off.
void cBackend::OnPickedOffRunner(cPickedOffRunnerEvent* event)
{
    cInGameState* state = mGame.GetState();
    cInGameTeam& team = state->mTeams[!state->GetBattingSide()];
    team.AddPitchingStat(PITCHING_PICKOFFS, (unsigned char)event->mPitcherIndex);
}

// A bunt or a fly that gave up the batter to move a runner.
void cBackend::OnSacrificeHit(cSacrificeHitEvent* event)
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    cInGameTeam& fielding = state->mTeams[!battingSide];
    cInGameTeam& batting = state->mTeams[battingSide];
    unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int throws = fielding.GetThrowingHand(pitcher);
    int bats = batting.GetBattingHand(batter);
    int battingSplit = throws == HAND_RIGHT;
    int pitchingSplit = BatsRight(throws, bats);
    switch (event->mKind) {
    case SACRIFICE_BUNT:
        batting.AddBattingSplitStat(BATTING_SACRIFICE_BUNTS, batter, battingSplit);
        fielding.AddPitchingSplitStat(PITCHING_SACRIFICE_BUNTS, pitcher, battingSplit);
        break;
    case SACRIFICE_FLY:
        batting.AddBattingSplitStat(BATTING_SACRIFICE_FLIES, batter, battingSplit);
        fielding.AddPitchingSplitStat(PITCHING_SACRIFICE_FLIES, pitcher, pitchingSplit);
        break;
    }
    mConditions->mPitchLog->SetPlayResult(PLAY_SACRIFICE_HIT);
}

// A club that has run out of substitutes gets no more injuries.
void cBackend::OnSubstitution(cPlayerSubstitutionEvent* event)
{
    int side = event->mIn->mInt708;
    if (!mGame.GetState()->mTeams[side].HasBenchAndBullpen())
        mGame.GetState()->mTeams[side].mInjuriesLeft = 0;
}

// The same after two players are replaced at once.
void cBackend::OnDoubleSwitch(cDoubleSwitchEvent* event)
{
    int side = event->mSecondIn->mInt708;
    if (!mGame.GetState()->mTeams[side].HasBenchAndBullpen())
        mGame.GetState()->mTeams[side].mInjuriesLeft = 0;
}

// Counts a wild pitch for the pitcher. A passed ball comes here too.
void cBackend::OnWildPitch()
{
    cInGameTeam& team = mGame.GetState()->mTeams[mGame.GetState()->mState.GetFieldingSide()];
    unsigned char pitcher = team.mLineup.mPositions[POSITION_PITCHER];
    team.SetPitchingStat(PITCHING_WILD_PITCHES, pitcher,
                         team.GetPitchingStat(PITCHING_WILD_PITCHES, pitcher, STATS_THIS_GAME) + 1,
                         STATS_THIS_GAME);
}

// The catcher drops the third strike: a strikeout, but no out yet.
void cBackend::OnDroppedThirdStrike()
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    int fieldingSide = state->GetFieldingSide();
    cInGameTeam& batting = state->mTeams[battingSide];
    cInGameTeam& fielding = state->mTeams[fieldingSide];
    unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int throws = fielding.GetThrowingHand(pitcher);
    int bats = batting.GetBattingHand(batter);
    int battingSplit = BatsRight(throws, bats);
    int pitchingSplit = bats == HAND_RIGHT;
    if (bats == HAND_BOTH)
        pitchingSplit = 1;
    batting.AddBattingSplitStat(BATTING_STRIKEOUTS, batter, battingSplit);
    CheckBattingRecord(batter, RECORD_SEASON_STRIKEOUTS);
    fielding.AddPitchingSplitStat(PITCHING_STRIKEOUTS, pitcher, pitchingSplit);
    CheckPitchingRecord(pitcher, RECORD_CAREER_PITCHER_STRIKEOUTS);
    CheckPitchingRecord(pitcher, RECORD_SEASON_PITCHER_STRIKEOUTS);
    fielding.AddFieldingStat(
        FIELDING_PUT_OUTS,
        mGame.GetState()->mTeams[fieldingSide].mLineup.mPositions[POSITION_CATCHER]);
    if (fieldingSide == TEAM_HOME)
        state->mState.mBattingSide = TEAM_AWAY;
    else
        state->mState.mBattingSide = TEAM_HOME;
    mConditions->mPitchLog->SetPitchResult(PITCH_STRIKE);
    mConditions->mPitchLog->SetPlayResult(PLAY_STRIKEOUT);
    mConditions->mPitchLog->OnPitchDone();
}

// Compares a pitcher with one of the league's pitching records after his total grew. Past the
// record it becomes his; within one of it the game is told, so that the announcers can say so.
void cBackend::CheckPitchingRecord(int rosterIndex, int record)
{
    cInGameState* state = mGame.GetState();
    cInGameTeam& team = state->mTeams[state->GetFieldingSide()];
    int playerID = team.mPlayers.mEntries[rosterIndex].mPlayerID;
    int near = 0;
    int values[NUM_PITCHING_RECORDS];
    values[RECORD_CAREER_PITCHER_STRIKEOUTS] =
        team.GetCareerPitchingStat(CAREER_PITCHER_STRIKEOUTS, rosterIndex);
    values[RECORD_CAREER_PITCHER_GAMES] =
        team.GetCareerPitchingStat(CAREER_PITCHER_GAMES, rosterIndex);
    values[RECORD_CAREER_SAVES] = team.GetCareerPitchingStat(CAREER_SAVES, rosterIndex);
    values[RECORD_CAREER_PITCHER_WALKS] =
        team.GetCareerPitchingStat(CAREER_PITCHER_WALKS, rosterIndex);
    values[RECORD_CAREER_WINS] = team.GetCareerPitchingStat(CAREER_WINS, rosterIndex);
    values[RECORD_SEASON_PITCHER_STRIKEOUTS] =
        team.GetSeasonPitchingSplitStat(PITCHING_STRIKEOUTS, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_PITCHER_GAMES] = team.GetSeasonPitchingStat(PITCHING_GAMES, rosterIndex);
    values[RECORD_SEASON_SAVES] = team.GetSeasonPitchingStat(PITCHING_SAVES, rosterIndex);
    values[RECORD_SEASON_PITCHER_WALKS] =
        team.GetSeasonPitchingSplitStat(PITCHING_WALKS, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_STARTS] = team.GetSeasonPitchingStat(PITCHING_STARTS, rosterIndex);
    values[RECORD_SEASON_COMPLETE_GAMES] =
        team.GetSeasonPitchingStat(PITCHING_COMPLETE_GAMES, rosterIndex);
    values[RECORD_SEASON_SHUTOUTS] = team.GetSeasonPitchingStat(PITCHING_SHUTOUTS, rosterIndex);
    values[RECORD_SEASON_WINS] = team.GetSeasonPitchingStat(PITCHING_WINS, rosterIndex);
    DatabaseRow28Index& records = mGame.GetState()->mPitchingRecords;
    int recordValue = records.ReadInt(RECORD_VALUE, record);
    int unk = records.ReadInt(RECORD_UNK1, record) == 1;
    int remaining = recordValue - values[record];
    char firstName[13];
    char lastName[16];
    records.ReadText(RECORD_FIRST_NAME, record, firstName);
    records.ReadText(RECORD_LAST_NAME, record, lastName);
    if (HashScopedTableKey(firstName, lastName) != playerID) {
        int distance = remaining < 0 ? -remaining : remaining;
        near = distance <= 1;
    }
    if (remaining < 0) {
        team.mPlayers.mPlayerRatings.ReadText(PLAYER_FIRST_NAME, rosterIndex, firstName);
        team.mPlayers.mPlayerRatings.ReadText(PLAYER_LAST_NAME, rosterIndex, lastName);
        records.WriteText(RECORD_FIRST_NAME, record, firstName, 0);
        records.WriteText(RECORD_LAST_NAME, record, lastName, 0);
        records.WriteInt(RECORD_VALUE, record, values[record]);
        records.WriteInt(RECORD_UNK1, record, 0);
    }
    if (near && gGameLoop->Count() > 0) {
        cTPScene* scene = gGameLoop->GetScene(0);
        cPitchingMilestoneEvent event(record, remaining, unk);
        RaiseEvent(&scene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
}

// The same for a batting record of the league. The two career milestones are only announced, since
// nobody owns them.
void cBackend::CheckBattingRecord(int rosterIndex, int record)
{
    cInGameState* state = mGame.GetState();
    cInGameTeam& team = state->mTeams[state->GetBattingSide()];
    int playerID = team.mPlayers.mEntries[rosterIndex].mPlayerID;
    int near = 0;
    int values[NUM_BATTING_RECORDS];
    values[RECORD_CAREER_HITS] = team.GetCareerBattingStat(CAREER_HITS, rosterIndex);
    values[RECORD_CAREER_RUNS] = team.GetCareerBattingStat(CAREER_RUNS, rosterIndex);
    values[RECORD_CAREER_STEALS] = team.GetCareerBattingStat(CAREER_STEALS, rosterIndex);
    values[RECORD_CAREER_HOME_RUNS] = team.GetCareerBattingStat(CAREER_HOME_RUNS, rosterIndex);
    values[RECORD_CAREER_RUNS_BATTED_IN] =
        team.GetCareerBattingStat(CAREER_RUNS_BATTED_IN, rosterIndex);
    values[RECORD_CAREER_HITS_MILESTONE] = team.GetCareerBattingStat(CAREER_HITS, rosterIndex);
    values[RECORD_CAREER_HOME_RUNS_MILESTONE] =
        team.GetCareerBattingStat(CAREER_HOME_RUNS, rosterIndex);
    values[RECORD_SEASON_HITS] =
        int(team.GetSeasonBattingSplitAverage(BATTING_HITS, rosterIndex, ALL_STAT_SPLITS));
    values[RECORD_SEASON_RUNS] = team.GetSeasonBattingStat(BATTING_RUNS, rosterIndex);
    values[RECORD_SEASON_STEALS] = team.GetSeasonBattingStat(BATTING_STEALS, rosterIndex);
    values[RECORD_SEASON_HOME_RUNS] =
        team.GetSeasonBattingSplitStat(BATTING_HOME_RUNS, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_RUNS_BATTED_IN] =
        team.GetSeasonBattingSplitStat(BATTING_RUNS_BATTED_IN, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_DOUBLES] =
        team.GetSeasonBattingSplitStat(BATTING_DOUBLES, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_TRIPLES] =
        team.GetSeasonBattingSplitStat(BATTING_TRIPLES, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_WALKS] =
        team.GetSeasonBattingSplitStat(BATTING_WALKS, rosterIndex, ALL_STAT_SPLITS);
    values[RECORD_SEASON_STRIKEOUTS] =
        team.GetSeasonBattingSplitStat(BATTING_STRIKEOUTS, rosterIndex, ALL_STAT_SPLITS);
    DatabaseRow28Index& records = mGame.GetState()->mBattingRecords;
    int recordValue = records.ReadInt(RECORD_VALUE, record);
    int unk = records.ReadInt(RECORD_UNK1, record) == 1;
    int remaining = recordValue - values[record];
    char firstName[13];
    char lastName[16];
    records.ReadText(RECORD_FIRST_NAME, record, firstName);
    records.ReadText(RECORD_LAST_NAME, record, lastName);
    if (HashScopedTableKey(firstName, lastName) != playerID) {
        int distance = remaining < 0 ? -remaining : remaining;
        near = distance <= 1;
    }
    if (remaining < 0) {
        if (record == RECORD_CAREER_HITS_MILESTONE || record == RECORD_CAREER_HOME_RUNS_MILESTONE)
            return;
        team.mPlayers.mPlayerRatings.ReadText(PLAYER_FIRST_NAME, rosterIndex, firstName);
        team.mPlayers.mPlayerRatings.ReadText(PLAYER_LAST_NAME, rosterIndex, lastName);
        records.WriteText(RECORD_FIRST_NAME, record, firstName, 0);
        records.WriteText(RECORD_LAST_NAME, record, lastName, 0);
        records.WriteInt(RECORD_VALUE, record, values[record]);
        records.WriteInt(RECORD_UNK1, record, 0);
    }
    if (near && gGameLoop->Count() > 0) {
        cTPScene* scene = gGameLoop->GetScene(0);
        cBattingMilestoneEvent event(record, remaining, unk, playerID);
        RaiseEvent(&scene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
}

// The games a player is suspended for after an ejection: usually none. Half the time a pitcher of
// the starting rotation gets one to three. Everybody else sits out five or six, or eight or nine.
int cBackend::GetSuspensionDays(int playerID, int teamID)
{
    int days = 0;
    const float chance = 0.16f;
    float roll = GetRandomFraction();
    int allowed = 0;
    if (mSettings->mSuspensions == 1 || (mSettings->mSuspensions == 2 && !mConditions->mLevel))
        allowed = 1;
    if (allowed == 1 && roll < chance) {
        float chances[2][3] = {{0.5f, 0.9f, 1.0f}, {0.0f, 0.8f, 1.0f}};
        int ranges[3][2] = {{1, 4}, {5, 7}, {8, 10}};
        unsigned int i = 0;
        int group = 1;  // 0 for a starting pitcher
        cDatabaseTableManager* database = gDatabase;
        for (; i < 5; ++i) {
            if (database->GetStarter(teamID, i) == playerID) {
                group = 0;
                break;
            }
        }
        float second = GetRandomFraction();
        for (i = 0; i < 3; ++i) {
            if (second < chances[group][i]) {
                unsigned int spread = ranges[i][1] - ranges[i][0];
                days = spread ? ranges[i][0] + rand() % spread : ranges[i][0];
                break;
            }
        }
    }
    return days;
}

// Counts the batter's plate appearance: his game played, his line in the box score, and a batter
// faced for the pitcher. An error made during it leaves the last two to the error.
void cBackend::AddPlateAppearance()
{
    cInGameState* state = mGame.GetState();
    bool battingSide = state->GetBattingSide();
    int fieldingSide = state->GetFieldingSide();
    cInGameTeam& batting = state->mTeams[battingSide];
    unsigned char batter = batting.GetCurrentBatterIndex();
    int playerID = batting.mPlayers.mEntries[batter].mPlayerID;
    if (!batting.GetBattingStat(BATTING_GAMES, batter, STATS_THIS_GAME))
        batting.AddBattingStat(BATTING_GAMES, batter);
    int found = 0;
    for (int i = 0; i < batting.mBattersUsedCount; ++i) {
        if (batting.mBattersUsed[(unsigned char)i].mPlayerID == playerID) {
            found = 1;
            break;
        }
    }
    if (!found) {
        int position;
        if (mSettings->mSceneType == kSceneTypeBaseball)
            position = batting.FindPositionByPlayer(playerID);
        else {
            cInGameTeam& team = mGame.GetState()->mTeams[battingSide];
            position = DatabasePositionToFieldPosition(team.GetPrimaryPosition(batter));
        }
        batting.AddBatterUsed(playerID, position, 0);
    }
    if (!mErrorMade) {
        cInGameTeam& fielding = mGame.GetState()->mTeams[fieldingSide];
        unsigned char pitcher = fielding.mLineup.mPositions[POSITION_PITCHER];
        int throws = fielding.GetThrowingHand(pitcher);
        int bats = batting.GetBattingHand(batter);
        int battingSplit = throws == HAND_RIGHT;
        int pitchingSplit = BatsRight(throws, bats);
        batting.AddBattingSplitStat(BATTING_PLATE_APPEARANCES, batter, battingSplit);
        fielding.AddPitchingSplitStat(PITCHING_BATTERS_FACED, pitcher, pitchingSplit);
    }
}

// Forgets the pitchers of record.
inline void cInGameData::Reset()
{
    mWinningPitcherID = 0;
    mLosingPitcherID = 0;
    mScore = 0;
}

// Starts a new game with nobody to win or lose it.
cInGameData::cInGameData() : mState(0), mWinningPitcherID(0), mLosingPitcherID(0)
{
    mState = new ((cMemHeap*)0) cInGameState;
    Reset();
}

// Sets the defaults and makes the log of plays.
cGameConditions::cGameConditions()
    : mPitchLog(0), mAttendance(1.0f), mFanInterest(0), mVisitorStrength(0.0f), mUnk1C(2), mBackend(0), mStadium(0x57),
      mPark(0x38), mClimate(4), mWindSpeed(0x1F), mWindDirection(0x10), mLongSleeves(0),
      mDate(kTradeDeadline), mTimeOfDay(0),
      mLevel(4), mSeasonGame(-1), mHasRivalryJoke(0), mHomeRunFactor(0.0f), mHitFactor(0.0f), mTripleFactor(0.0f),
      mDoubleFactor(0.0f)
{
    mShortGame = 0;
    if (!mPitchLog)
        mPitchLog = new ((cMemHeap*)0) cPitchLog;
    Reset();
}

// The log is not freed.
cGameConditions::~cGameConditions()
{
}

// Sets up the default stadium and date for a new game.
void cGameConditions::Reset()
{
    mStadium = 9;
    mPark = GetStadiumBallpark(mStadium);
    mWindSpeed = 10;
    mClimate = 0;
    mTimeOfDay = 0;
    mWindDirection = 0;
    PackedCalendarDate date(kTradeDeadline.day, kTradeDeadline.month, 2005);
    mShortGame = 0;
    mDate = date;
    ClearLog();
}

// Empties the log of plays, and takes the conditions away from the game that had them.
void cGameConditions::ClearLog()
{
    mPitchLog->Clear();
    mBackend = 0;
}

// The seats in each park.
static const int gParkCapacities[NUM_BALLPARKS] = {
    49115, 45050, 49033, 50345, 43500, 40120, 50449, 56000, 34898, 42059, 48678, 43389, 40793, 41900,
    40950, 43662, 48190, 42500, 38365, 36331, 45016, 47772, 41584, 57405, 50516, 43772, 50091, 47098,
    39558, 57478, 47690, 39000, 74483, 30274, 35000, 35000, 32000, 55600, 45919, 46500, 55000, 67544,
    33000, 34000, 52416, 62382, 18572, 21780, 17000, 12000, 9453, 9134, 10570, 15685, 14350, 17000,
};

// Moves the game to a stadium. The owner's own park has the seats and the additions bought for it.
void cGameConditions::SetStadium(int stadium)
{
    mStadium = stadium;
    mPark = GetStadiumBallpark(stadium);
    mCapacity = 0;
    mStandGoodCount = 0;
    mUnk78 = 0;
    if (mPark == PARK_OWNER) {
        if (gDatabase->GetOwnerStadium()->IsBuilt()) {
            mUnk78 = gDatabase->GetOwnerStadium()->GetOptions(0)->GetSelection();
            cSeatingUpgrade* seats = (cSeatingUpgrade*)gDatabase->GetOwnerStadium()->GetUpgrade(1);
            int i;
            for (i = 0; i < 5; ++i)
                mCapacity += seats->GetSectionSeats(i);
            int found[13];
            for (i = 0; i < 13; ++i)
                found[i] = 0;
            for (i = 0; i < 13; ++i) {
                for (int j = 0; j < 9; ++j) {
                    if (gDatabase->GetOwnerFinances()->GetStands()->GetCount(j) > 0
                        && gDatabase->GetOwnerFinances()->GetStands()->GetStandStock(i, j) > 0
                        && !found[i]) {
                        found[i] = 1;
                        mStandGoods[mStandGoodCount] = i;
                        ++mStandGoodCount;
                    }
                }
            }
        }
    } else {
        mCapacity = gParkCapacities[mPark];
    }
}

// Four chances in percent for each stadium: in March and April, in May and June, in July and August,
// and in the rest of the year. Stadiums 73, 75 and 77 are listed twice, and only the first of the two counts.
cLongSleeveChances gLongSleeveChances[NUM_LONG_SLEEVE_CHANCES] = {
    { 8, { 10, 0, 0, 10 } }, { 17, { 40, 20, 0, 40 } }, { 25, { 40, 20, 0, 40 } }, { 0, { 10, 0, 0, 10 } },
    { 4, { 30, 10, 0, 30 } }, { 13, { 30, 10, 0, 30 } }, { 3, { 30, 10, 0, 30 } },
    { 14, { 20, 0, 0, 20 } }, { 18, { 30, 10, 0, 30 } }, { 9, { 30, 10, 0, 30 } },
    { 32, { 30, 10, 0, 30 } }, { 28, { 40, 20, 0, 40 } }, { 1, { 10, 0, 0, 10 } },
    { 5, { 40, 20, 0, 40 } }, { 7, { 10, 0, 0, 10 } }, { 20, { 20, 10, 0, 20 } },
    { 19, { 40, 20, 0, 40 } }, { 31, { 30, 10, 0, 30 } }, { 11, { 30, 10, 0, 30 } },
    { 16, { 10, 0, 0, 10 } }, { 15, { 30, 10, 0, 30 } }, { 22, { 30, 10, 0, 30 } },
    { 2, { 20, 0, 0, 20 } }, { 30, { 10, 0, 0, 10 } }, { 24, { 10, 0, 0, 10 } }, { 26, { 30, 10, 0, 30 } },
    { 21, { 30, 10, 0, 30 } }, { 33, { 30, 10, 0, 30 } }, { 35, { 30, 10, 0, 30 } },
    { 36, { 30, 10, 0, 30 } }, { 37, { 30, 10, 0, 30 } }, { 38, { 30, 10, 0, 30 } },
    { 73, { 30, 10, 0, 30 } }, { 34, { 30, 10, 0, 30 } }, { 75, { 30, 10, 0, 30 } },
    { 48, { 20, 10, 0, 20 } }, { 55, { 80, 40, 20, 80 } }, { 62, { 80, 40, 20, 80 } },
    { 41, { 20, 10, 0, 20 } }, { 45, { 60, 30, 10, 60 } }, { 51, { 60, 30, 10, 60 } },
    { 44, { 60, 30, 10, 60 } }, { 52, { 40, 20, 0, 40 } }, { 56, { 60, 30, 10, 60 } },
    { 49, { 60, 30, 10, 60 } }, { 77, { 0, 0, 0, 0 } }, { 68, { 60, 30, 10, 60 } },
    { 64, { 80, 40, 20, 80 } }, { 42, { 20, 10, 0, 20 } }, { 46, { 80, 40, 20, 80 } },
    { 47, { 20, 10, 0, 20 } }, { 58, { 20, 10, 0, 20 } }, { 57, { 80, 40, 20, 80 } },
    { 67, { 60, 30, 10, 60 } }, { 50, { 60, 30, 10, 60 } }, { 54, { 20, 10, 0, 20 } },
    { 53, { 60, 30, 10, 60 } }, { 60, { 60, 30, 10, 60 } }, { 43, { 40, 20, 0, 40 } },
    { 66, { 20, 10, 0, 20 } }, { 61, { 20, 10, 0, 20 } }, { 63, { 60, 30, 10, 60 } },
    { 59, { 60, 30, 10, 60 } }, { 70, { 0, 0, 0, 0 } }, { 72, { 0, 0, 0, 0 } }, { 71, { 0, 0, 0, 0 } },
    { 69, { 0, 0, 0, 0 } }, { 12, { 30, 10, 0, 30 } }, { 23, { 30, 10, 0, 30 } },
    { 27, { 30, 10, 0, 30 } }, { 29, { 20, 0, 0, 20 } }, { 6, { 30, 10, 0, 30 } },
    { 10, { 30, 10, 0, 30 } }, { 65, { 60, 30, 10, 60 } }, { 78, { 40, 20, 0, 40 } },
    { 79, { 40, 20, 0, 40 } }, { 80, { 40, 20, 0, 40 } }, { 81, { 40, 20, 0, 40 } },
    { 82, { 40, 20, 0, 40 } }, { 83, { 40, 20, 0, 40 } }, { 76, { 40, 20, 0, 40 } },
    { 74, { 40, 20, 0, 40 } }, { 73, { 40, 40, 0, 40 } }, { 75, { 40, 40, 0, 40 } },
    { 77, { 40, 40, 0, 40 } }, { 39, { 30, 10, 0, 30 } }, { 40, { 30, 10, 0, 30 } },
    { 84, { 30, 10, 0, 30 } }, { 86, { 30, 10, 0, 30 } }, { 85, { 30, 10, 0, 30 } },
};

// Decides by the stadium and the month if the players wear long sleeves. roll is from 0 to 99.
void cGameConditions::RollLongSleeves(int roll)
{
    int chance = -1;
    for (unsigned int i = 0; i < NUM_LONG_SLEEVE_CHANCES; ++i) {
        if (gLongSleeveChances[i].mStadium == mStadium) {
            if (mDate.month >= 3 && mDate.month <= 4) {
                chance = gLongSleeveChances[i].mChances[0];
                break;
            }
            if (mDate.month >= 5 && mDate.month <= 6) {
                chance = gLongSleeveChances[i].mChances[1];
                break;
            }
            if (mDate.month >= 7 && mDate.month <= 8) {
                chance = gLongSleeveChances[i].mChances[2];
                break;
            }
            chance = gLongSleeveChances[i].mChances[3];
            break;
        }
    }
    mLongSleeves = roll < chance;
}

// The goods that the stands in the owner's park have in stock, and how many kinds there are.
int* cGameConditions::GetStandGoods(int* count)
{
    *count = mStandGoodCount;
    return mStandGoods;
}
