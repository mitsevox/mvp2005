// Reads the parameters of the spoken lines out of the state of the play. The file's name is ours.
#include "common/database/ingamedata/pitchlog.h"
#include "common/audio/speechstate.h"

#include <stdlib.h>
#include <string.h>

#include "common/ai/fielder/fielderai.h"
#include "common/assetmanager/assetmanager.h"
#include "common/clamp.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/interface/pitchmeter.h"
#include "common/audio/speechparms.h"

int ComparePitchSelectionScores(const void* lhs, const void* rhs);

int GetPitches(cBackend* game, cInGameTeam* teams, int side, int player, int** pitchTypes, int** pitchRatings);

// The coldest and the warmest a month gets in a city, in degrees Fahrenheit.
struct TemperatureRange {
    float mLow;
    float mHigh;
};

// Half of the contact and power ratings that count as full marks, by the level that the team plays at.
static const int gFullContact[4] = {50, 45, 38, 43};
static const int gFullPower[4] = {50, 45, 39, 38};

#define MIN(a, b) ((a) > (b) ? (b) : (a))

// Whether the pitcher has a recording of their name. Those without have an ID from 20000 on.
inline bool HasNoRecordedName(cPlayer* player)
{
    return player->Get(PLAYERATTRIB_AUDIOID) > 19999;
}

// Notes how far outside the strike zone the pitch crossed the plate. Inside it both parts are zero.
void PlayState::SavePitchLocation(const cBallActor* ball)
{
    COORD2 point = ball->mZonePoint;
    mPitchLocation = gZeroCoord2;
    if (point.x > 1.0f) {
        mPitchLocation.x = point.x - 1.0f;
    }
    if (point.x < -1.0f) {
        mPitchLocation.x = point.x + 1.0f;
    }
    if (point.y > 1.0f) {
        mPitchLocation.y = point.y - 1.0f;
    }
    if (point.y < -1.0f) {
        mPitchLocation.y = point.y + 1.0f;
    }
}

// The number of a zone in the recordings, which mirror the zones left and right for one of the hands.
int PlayState::GetRecordedZone(int zone, int mirrored)
{
    int spot = 27;
    switch (zone) {
    case 0:
        spot = 7;
        break;
    case 1:
        spot = mirrored ? 10 : 4;
        break;
    case 2:
        spot = mirrored ? 4 : 10;
        break;
    case 3:
        spot = 6;
        break;
    case 4:
        spot = mirrored ? 9 : 3;
        break;
    case 5:
        spot = mirrored ? 3 : 9;
        break;
    case 6:
        spot = 5;
        break;
    case 7:
        spot = mirrored ? 8 : 2;
        break;
    case 8:
        spot = mirrored ? 2 : 8;
        break;
    }
    return spot;
}

// Keeps the number of the last pitch where the play may leave it.
void PlayState::ClampLastPitch()
{
    mLastPitch = Clamp(mLastPitch, -1, 8);
}

// The batter's power and contact against the hand of this pitcher.
void PlayState::GetBatterStrengths(float* power, float* contact)
{
    int hand = mPitcher->IsRightHanded();
    *contact = mBatter->GetBatterNormalized(LRATTRIB_CONTACT, hand);
    *power = mBatter->GetBatterNormalized(LRATTRIB_POWER, hand);
}

// The pitches that the pitcher can throw, the best one first.
int PlayState::GetPitches(cPitchTables::PitchEntry* entries)
{
    cTPScene* scene = mPitcher->mScene;
    int side = scene->mBackend->mGame.mState->mState.GetFieldingSide();
    cPitchTables* tables = scene->mUnk700->mPitcherAI->GetPitchTables();
    int count = tables->GetPitchCount(side);
    for (int i = 0; i < count; i++) {
        tables->GetPitchEntry(side, i, &entries[i], 0);
    }
    qsort(entries, count, sizeof(entries[0]), ComparePitchSelectionScores);
    return count;
}

// The column that a pitcher's ratings keep a pitch in, or 28 without it.
int PlayState::FindPitchColumn(int pitch, int playerID)
{
    int column = 28;
    cInGameTeam* team = gGameStore->mGames[0]->mGame.mState->GetTeam(mPitcher->mInt708);
    unsigned int row = team->FindRosterIndex(playerID, 1);
    if (team->mPlayers.mPitcherRatings.ReadInt(6, row) == pitch) {
        column = 6;
    } else if (team->mPlayers.mPitcherRatings.ReadInt(11, row) == pitch) {
        column = 11;
    } else if (team->mPlayers.mPitcherRatings.ReadInt(16, row) == pitch) {
        column = 16;
    } else if (team->mPlayers.mPitcherRatings.ReadInt(21, row) == pitch) {
        column = 21;
    }
    return column;
}

// How well the pitcher throws a pitch. Fastballs are left out.
float PlayState::GetPitchRating(int playerID, int pitch)
{
    float rating = 0.0f;
    if (pitch != 15 && pitch != 8) {
        int column = FindPitchColumn(pitch, playerID);
        if (column != 28) {
            cInGameTeam* team = gGameStore->mGames[0]->mGame.mState->GetTeam(mPitcher->mInt708);
            unsigned int row = team->FindRosterIndex(playerID, 1);
            switch (column) {
            case 6:
                rating = ReadNormalizedDatabaseField(&team->mPlayers.mPitcherRatings, 7, row);
                break;
            case 11:
                rating = ReadNormalizedDatabaseField(&team->mPlayers.mPitcherRatings, 12, row);
                break;
            case 16:
                rating = ReadNormalizedDatabaseField(&team->mPlayers.mPitcherRatings, 17, row);
                break;
            case 21:
                rating = ReadNormalizedDatabaseField(&team->mPlayers.mPitcherRatings, 22, row);
                break;
            }
        }
    }
    return rating;
}

// Whether a pitch is nothing special: a fastball of 92 miles an hour or less, or another pitch that
// the pitcher is not rated highly for.
int PlayState::IsOrdinaryPitch(int playerID, int pitch, int speed)
{
    int isOrdinary = 1;
    if (pitch == 15 || pitch == 8) {
        if (speed > 92) {
            isOrdinary = 0;
        }
    } else if (GetPitchRating(playerID, pitch) >= 0.85f) {
        isOrdinary = 0;
    }
    return isOrdinary;
}

// Whether a player has no star power to speak of.
bool PlayState::IsLowStarPower(int value)
{
    return value <= 1;
}

// What the last pitch was: a fastball, a slider and so on.
int PlayState::GetPitchTypeMask()
{
    return PitchTypeToMask(mPitches[mLastPitch].mType);
}

// How fast the last pitch was, by its type.
int PlayState::GetPitchSpeedMask()
{
    return PitchSpeedToMask(mPitches[mLastPitch].mType, mPitches[mLastPitch].mSpeed);
}

// What there is to say about a batter who comes up: the first of the game, the first of the home team
// in a game without runs, many times at bat, a switch hitter, a strong one.
int PlayState::GetBatterIntroMask()
{
    int mask = 0;
    cInGameState* state = mPitcher->mScene->mBackend->mGame.mState;
    int battingRuns = state->GetTeam(mBattingSide)->GetRuns();
    int fieldingRuns = state->GetTeam(mBattingSide == 0)->GetRuns();
    int isSecond = 0;
    if (mUnk3B8 && mInning == 1 && mBattingSide == 1 && mUnk3C == 1 && mOuts == 0 && mRunnersOn == 0 &&
        battingRuns == 0 && fieldingRuns == 0) {
        isSecond = 1;
    }
    if (isSecond) {
        mask |= 2;
    }
    if (mUnk3B8 && mHalf == 0 && battingRuns == 0 && fieldingRuns == 0 && mRunnersOn == 0 && mOuts == 0) {
        mask |= 1;
    }
    if (GetAtBatsMask() == 0x4000) {
        mask |= 4;
    }
    if (GetBatterHandMask() == 4) {
        mask |= 8;
    }
    float contact;
    float power;
    GetBatterStrengths(&power, &contact);
    const float strong = 1.6f;
    if (power + contact >= strong) {
        mask |= 0x10;
    }
    return mask;
}

// The balls and strikes on the batter, for a line that reads the count out.
int PlayState::GetCountBit()
{
    return CountToBit(mBalls, mStrikes);
}

// The balls and strikes on the batter, with what makes the count a tight one.
int PlayState::GetCountMask()
{
    return CountToMask(mBalls, mStrikes);
}

// How far apart the teams are and how many runs the game has seen.
int PlayState::GetGameScoreMask()
{
    int homeRuns = mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int difference = homeRuns - awayRuns;
    int total = homeRuns + awayRuns;
    return GameLeadToMask(difference < 0 ? -difference : difference) | TotalRunsToMask(total);
}

// How far apart the teams are.
int PlayState::GetLeadMask()
{
    int homeRuns = mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int difference = homeRuns - awayRuns;
    return LeadToMask(difference < 0 ? -difference : difference);
}

// One of two ways to say it.
int PlayState::GetRandomBit()
{
    int number = rand();
    number %= 100;
    int bit = 1;
    if (number > 50) {
        bit = 2;
    }
    return bit;
}

// Which third of the game it is: early, in the middle or late. Extra innings have no line.
int PlayState::GetGameThirdMask()
{
    int progress = GameProgressToMask(mPitcher->mScene->mBackend->mSettings->mInningLimit, mInning);
    if (progress == 1) {
        return 1;
    } else if (progress == 2) {
        return 2;
    } else if (progress == 4) {
        return 4;
    } else {
        return 0;
    }
}

// How far the game has come.
int PlayState::GetGameProgressMask()
{
    return GameProgressToMask(mPitcher->mScene->mBackend->mSettings->mInningLimit, mInning);
}

// Where on the field the ball was hit to.
int PlayState::GetHitDirectionMask()
{
    return HitDirectionToMask(mHitDepth, mLandingArea, mHitSide, mAtWall, mCloseToWall, mPitcher->mScene);
}

// Which gap between two infielders the ball was hit through.
int PlayState::GetInfieldGapMask()
{
    return InfieldGapToMask(mHitDepth, mCatchDepth, mLandingArea, mHitType, mHitKind, mPitcher->mScene, &mUnk468,
                            &mUnk474, &mUnk480);
}

// Whether the ball was hit hard or weakly.
int PlayState::GetHitStrengthMask()
{
    return HitStrengthToMask(mHitStrength);
}

// Whether the batter pulled the ball or went the other way.
int PlayState::GetHitSideMask()
{
    return HitSideToMask(mHitSide, mBatter->IsLeftHandedBatter());
}

// Whether the bat broke, or else how well it met the ball.
int PlayState::GetBatContactMask()
{
    return BatContactToMask(mBrokeBat, mBatShare);
}

// How tired the pitcher is, once warmed up.
int PlayState::GetFatigueMask()
{
    return FatigueToMask(mPitcher->GetEffectiveStamina(), mPitcher->GetWarmth());
}

// How tired the pitcher is, without the last of the cases that GetFatigueMask tells apart.
int PlayState::GetFatigueLevelMask()
{
    int fatigue = FatigueToMask(mPitcher->GetEffectiveStamina(), mPitcher->GetWarmth());
    int mask = 0;
    if (fatigue == 1) {
        mask = 1;
    } else if (fatigue == 2) {
        mask = 2;
    } else if (fatigue == 4) {
        mask = 4;
    }
    return mask;
}

// A ball that no fielder gets to. A foul ball on the ground has no line.
int PlayState::GetUnreachableHitMask()
{
    int canReach = 0;
    cAIManager* manager = mPitcher->mScene->mUnk700;
    cFielderAI* fielderAI = manager->mFielderAI;
    cBatterAI* batterAI = manager->mUnk3A4;
    cPlayer* fielder = fielderAI->GetSelectedFielder();
    int hit = batterAI->mOutcome.mLastSafeBase;
    if (fielder != 0) {
        canReach = fielderAI->CanReachFieldingPlay(fielder);
    }
    int mask = UnreachableHitToMask(canReach, hit);
    if (canReach == 0 && hit == 1 && mHitKind == HIT_BLOOP && mHitDepth == 1) {
        mask = 0;
    }
    return mask;
}

// The outs of a double or a triple play, counted by the entry that the batter has among the runners.
int PlayState::GetMultiplePlayMask()
{
    const PlayRunner* runner = 0;
    for (int i = mRunnerCount - 1; i >= 0; i--) {
        if (mRunners[i].mPlayer == mBatter) {
            runner = &mRunners[i];
            break;
        }
    }
    if (runner) {
        int isLine = 0;
        int didSwing = 0;
        if (IsBunt()) {
            didSwing = 1;
        }
        if (mLandingArea == 4 || mLandingArea == 6) {
            isLine = 1;
        }
        return MultiplePlayToMask(runner->mUnk10, mUnk3B8, didSwing, isLine, runner->mUnkC, mHitKind);
    }
    return 0;
}

// How the ball was hit.
int PlayState::GetHitKindMask()
{
    return HitKindToMask(mHitKind);
}

// The part of foul ground that the ball came down in.
int PlayState::GetFoulAreaMask()
{
    return FoulAreaToMask(mLandingArea, mHitDepth, mInStands);
}

// Whether a half-inning is over, and which one, for the lines between the innings.
int PlayState::GetInningStateMask()
{
    return InningStateToMask(this);
}

// Where a pitch out of the strike zone went. A pitch that was aimed there has no line.
int PlayState::GetPitchLocationMask()
{
    cPitcherAI* pitcherAI = mPitcher->mScene->mUnk700->mPitcherAI;
    COORD2 target = pitcherAI->GetPitchTarget();
    if (pitcherAI->IsWithin(&target, 1.0f) == true) {
        return 0;
    }
    return PitchLocationToMask(mPitchLocation.x, mPitchLocation.y, mBatter->IsLeftHandedBatter());
}

// The runs that came in on this play.
int PlayState::GetRunsScoredMask()
{
    return RunsScoredToMask(mRunsScored);
}

// The recording of the batter's name.
int PlayState::GetBatterName()
{
    return GetNameNumber(mBatter->Get(PLAYERATTRIB_AUDIOID));
}

// The batter's place in the batting order.
int PlayState::GetLineupSpotBit()
{
    return LineupSpotToBit((unsigned char)mPitcher->mScene->mBackend->mGame.mState->GetTeam(mBattingSide)
                               ->mLineup.mOrder.GetPosition());
}

// The pitcher of the team that leads.
int PlayState::GetLeadingPitcherName()
{
    cPlayer* pitcher;
    if (IsTeamAhead(TEAM_HOME, this)) {
        pitcher = mPitcher->mScene->GetLineupPlayer(TEAM_HOME, POSITION_PITCHER);
    } else {
        pitcher = mPitcher->mScene->GetLineupPlayer(TEAM_AWAY, POSITION_PITCHER);
    }
    return GetNameNumber(pitcher->Get(PLAYERATTRIB_AUDIOID));
}

// The recording of the pitcher's name.
int PlayState::GetPitcherName()
{
    return GetNameNumber(mPitcher->Get(PLAYERATTRIB_AUDIOID));
}

// Which game of its series this one is.
int PlayState::GetSeriesGameMask()
{
    const cBackend* game = mPitcher->mScene->mBackend;
    return SeriesGameToMask(game->mGame.mState->mTeams[TEAM_HOME].mRecord.mKey,
                            game->mGame.mState->mTeams[TEAM_AWAY].mRecord.mKey,
                            game->mConditions->mSeasonGame, game);
}

// What the two teams are to each other, such as rivals in a division.
int PlayState::GetMatchupMask()
{
    return MatchupToMask(mPitcher->mScene->mBackend);
}

// Where in the strike zone the pitch was aimed.
int PlayState::GetPitchZoneMask()
{
    int zone = -1;
    bool taken = false;
    cBallActor* ball = mPitcher->mScene->mBall;
    cPitcherAI* pitcherAI = mPitcher->mScene->mUnk700->mPitcherAI;
    COORD2 target = pitcherAI->GetPitchTarget();
    if (pitcherAI->IsWithin(&target, 1.0f) == true) {
        zone = ball->GetZoneIndex(mBatter->IsLeftHandedBatter(), 0);
        taken = ball->IsInZoneCorner();
    }
    bool unknown = false;
    if (IsBunt() && mUnk40C) {
        unknown = true;
    }
    return PitchZoneToMask(zone, taken, unknown);
}

// Whether the batter swung too early or too late.
int PlayState::GetSwingTimingMask()
{
    return SwingTimingToMask(mSwingTiming);
}

// Whether the team at bat is behind, level or ahead.
int PlayState::GetScoreComparisonMask()
{
    cInGameState* state = mPitcher->mScene->mBackend->mGame.mState;
    int battingRuns = state->GetTeam(mBattingSide)->GetRuns();
    int fieldingRuns = state->GetTeam(mBattingSide == 0)->GetRuns();
    return CompareToMask(battingRuns, fieldingRuns);
}

// The outs of the half-inning.
int PlayState::GetOutsMask()
{
    return OutsToMask(mOuts);
}

// Who is on base once the play is over. The batter and each runner go by the base that they reached or are
// on their way to.
int PlayState::GetReachedRunnersMask()
{
    cPlayer* runners[4] = {0};
    if (mUnk400 == 1) {
        runners[0] = mBatter;
        if (mBases[0].mPlayer) {
            runners[1] = mBases[0].mPlayer;
        } else {
            runners[1] = mBases[1].mPlayer;
        }
        if (mBases[0].mPlayer && mBases[1].mPlayer) {
            runners[2] = mBases[1].mPlayer;
        } else {
            runners[2] = mBases[2].mPlayer;
        }
    } else {
        if (mBatter && !mBatter->GetFlag04_2() && !mBatter->IsOut() && mBatter->GetTargetBase() > 0 &&
            mBatter->GetTargetBase() <= 2) {
            runners[mBatter->GetTargetBase()] = mBatter;
        } else if (mBatter && mBatter->GetInt40() != -1) {
            runners[mBatter->GetInt40()] = mBatter;
        }
        for (int i = 0; i < mRunnerCount; i++) {
            PlayRunner& record = mRunners[i];
            cPlayer* runner = record.mPlayer;
            if (runner && !runner->GetFlag04_2() && !runner->IsOut() && record.mBase > 0 && record.mBase <= 2) {
                runners[record.mBase] = runner;
            } else if (record.mPlayer->GetInt40() != -1) {
                runners[runner->GetInt40()] = runner;
            }
        }
    }
    return RunnersToMask(runners[0], runners[1], runners[2]);
}

// Which bases have a runner on them.
int PlayState::GetRunnersMask()
{
    return RunnersToMask(mBases[0].mPlayer, mBases[1].mPlayer, mBases[2].mPlayer);
}

// The runners who are left on base when nobody scored.
int PlayState::GetStrandedRunnersMask()
{
    if (mRunsScored > 0) {
        return 0;
    }
    return RunnersToMask(mBases[0].mPlayer, mBases[1].mPlayer, mBases[2].mPlayer);
}

// Day or night. An evening game counts as a night game.
int PlayState::GetTimeOfDayMask()
{
    int timeOfDay = mPitcher->mScene->mBackend->mConditions->mTimeOfDay;
    if (timeOfDay == 1) {
        timeOfDay = 2;
    }
    return TimeOfDayToMask(timeOfDay);
}

// The pattern that the grass is mowed in.
int PlayState::GetMowPatternMask()
{
    return MowPatternToMask(gAssetManager->GetMowPattern());
}

// The temperature is made up from what the city's month is like. In the evening and at night the line
// is one step colder now and then.
int PlayState::GetTemperatureMask()
{
    // By climate, from February on.
    static const TemperatureRange gTemperatures[4][8] = {
        {{50.0f, 65.0f}, {55.0f, 70.0f}, {60.0f, 80.0f}, {80.0f, 100.0f},
         {77.0f, 110.0f}, {80.0f, 100.0f}, {70.0f, 90.0f}, {60.0f, 75.0f}},
        {{47.0f, 62.0f}, {52.0f, 67.0f}, {57.0f, 77.0f}, {77.0f, 97.0f},
         {84.0f, 110.0f}, {77.0f, 97.0f}, {67.0f, 87.0f}, {57.0f, 72.0f}},
        {{44.0f, 59.0f}, {49.0f, 64.0f}, {54.0f, 74.0f}, {74.0f, 94.0f},
         {81.0f, 110.0f}, {74.0f, 90.0f}, {64.0f, 84.0f}, {54.0f, 69.0f}},
        {{40.0f, 55.0f}, {45.0f, 60.0f}, {50.0f, 70.0f}, {70.0f, 90.0f},
         {77.0f, 110.0f}, {70.0f, 90.0f}, {60.0f, 80.0f}, {50.0f, 65.0f}},
    };
    const float chance = 0.15f;
    const cBackend* game = mPitcher->mScene->mBackend;
    PackedCalendarDate date = game->mConditions->mDate;
    int climate = game->mConditions->mClimate;
    float part = (float)(rand() % 100) * 0.01f;
    float temperature = gTemperatures[climate][date.month - 2].mLow +
                        part * (gTemperatures[climate][date.month - 2].mHigh - gTemperatures[climate][date.month - 2].mLow);
    int mask = TemperatureToMask(temperature);
    if (game->mConditions->mTimeOfDay == 1 || game->mConditions->mTimeOfDay == 2) {
        if ((float)(rand() % 100) * 0.01f < chance && mask != 4) {
            mask *= 2;
        }
    }
    return mask;
}

// What the sky is like above this ballpark.
int PlayState::GetCloudCoverMask()
{
    int ballpark = GetStadiumBallpark(mPitcher->mScene->mBackend->mConditions->mStadium);
    return CloudCoverToMask(ballpark, mPitcher->mScene->mBackend->mConditions->mTimeOfDay);
}

// The recording of the batter's name, the same as GetBatterName.
int PlayState::GetBatterNameNumber()
{
    return GetNameNumber(mBatter->Get(PLAYERATTRIB_AUDIOID));
}

// The recording of the pitcher's name, the same as GetPitcherName.
int PlayState::GetPitcherNameNumber()
{
    return GetNameNumber(mPitcher->Get(PLAYERATTRIB_AUDIOID));
}

// How good the batter is against left-handed pitchers, in contact or power, whichever is better.
int PlayState::GetAgainstLeftMask()
{
    float contact = mBatter->GetBatterNormalized(LRATTRIB_CONTACT, 0);
    float power = mBatter->GetBatterNormalized(LRATTRIB_POWER, 0);
    float best = contact < power ? power : contact;
    return AgainstLeftToMask(best);
}

// How good the batter is against right-handed pitchers, in contact or power, whichever is better.
int PlayState::GetAgainstRightMask()
{
    float contact = mBatter->GetBatterNormalized(LRATTRIB_CONTACT, 1);
    float power = mBatter->GetBatterNormalized(LRATTRIB_POWER, 1);
    float best = contact < power ? power : contact;
    return AgainstRightToMask(best);
}

// The side that a switch hitter is better from.
int PlayState::GetBetterSideMask()
{
    float leftContact = mBatter->GetBatterNormalized(LRATTRIB_CONTACT, 0);
    float leftPower = mBatter->GetBatterNormalized(LRATTRIB_POWER, 0);
    float rightContact = mBatter->GetBatterNormalized(LRATTRIB_CONTACT, 1);
    float rightPower = mBatter->GetBatterNormalized(LRATTRIB_POWER, 1);
    int mask = 1;
    if (leftContact + leftPower <= rightContact + rightPower) {
        mask = 2;
    }
    return mask;
}

// How good a contact hitter the batter is. In a franchise their average of the season must bear it out.
int PlayState::GetContactMask()
{
    int level = mPitcher->mScene->mBackend->mGame.mState->GetTeam(mBatter->mInt708)->mRecord.mLevel;
    int hand = mPitcher->IsRightHanded();
    int contact = mBatter->GetBatterRating(LRATTRIB_CONTACT, hand);
    float full = gFullContact[level] * 2.0f;
    float part = MIN(contact / full, 1.0f);
    int mask = ContactHitterToMask(part);
    if (cFESettings::Get()->IsFranchise()) {
        float average = mBatter->GetBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS, STATS_SEASON);
        if (mask == 1 || mask == 2) {
            if (average < 0.275f) {
                mask = 0;
            }
        } else if (mask == 4 || mask == 8) {
            if (average >= 0.275f) {
                mask = 0;
            }
        }
    }
    return mask;
}

// What the batter does well or badly against this pitcher's hand: contact, power or both. Pitching by
// a pitcher and by a player who is no pitcher have different lines.
int PlayState::GetBatterStrengthsMask()
{
    const cBackend* game = mPitcher->mScene->mBackend;
    int level = game->mGame.mState->GetTeam(mBatter->mInt708)->mRecord.mLevel;
    int hand = mPitcher->IsRightHanded();
    int contactRating = mBatter->GetBatterRating(LRATTRIB_CONTACT, hand);
    int powerRating = mBatter->GetBatterRating(LRATTRIB_POWER, hand);
    float fullPower = gFullPower[level] * 2.0f;
    float fullContact = gFullContact[level] * 2.0f;
    float power = MIN(powerRating / fullPower, 1.0f);
    float contact = MIN(contactRating / fullContact, 1.0f);
    return BatterStrengthsToMask(
        contact, power,
        game->mGame.mState->GetTeam(game->mGame.mState->mState.GetFieldingSide())->IsPlayerPitcher(mPitcher->mInt704));
}

// Whether the last pitch was a special one.
int PlayState::GetPitchQualityMask()
{
    int speed = mPitches[mLastPitch].mSpeed;
    int pitch = mPitches[mLastPitch].mType;
    return CaseToMask(IsOrdinaryPitch(mPitcher->mInt704, pitch, speed));
}

// What the pitcher does well: the fastball, the pitches that break and how they go with it, more than two
// good pitches, a great one, strikeouts and walks. For a closer it also counts how large pitching statistic
// 7 of the season is next to the wins. Which one that is is unknown.
int PlayState::GetPitcherStrengthsMask()
{
    int mask = 0;
    cPlayer* pitcher = mPitcher;
    int playerID = pitcher->mInt704;
    cInGameState* state = pitcher->mScene->mBackend->mGame.mState;
    cInGameTeam* team = state->GetTeam(state->mState.GetFieldingSide());
    cPitchTables::PitchEntry entries[5];
    int count = GetPitches(entries);
    const float greatFastball = 0.9f;
    const float goodFastball = 0.85f;
    const float poorFastball = 0.8f;
    const float goodMovement = 0.85f;
    const float goodBreaking = 0.85f;
    const float goodPitch = 0.85f;
    const float greatPitch = 0.9f;
    bool hasGreatFastball = false;
    bool hasGoodFastball = false;
    bool hasPoorFastball = false;
    int greatCount = 0;
    int movementCount = 0;
    int goodBreakingCount = 0;
    int goodCount = 0;
    for (int i = 0; i < count; i++) {
        float movement = entries[i].mMovement;
        float score = entries[i].GetBaseScore();
        int pitch = entries[i].mPitch;
        if (pitch == 15) {
            if (score >= greatFastball) {
                hasGreatFastball = true;
            }
            if (score >= goodFastball) {
                hasGoodFastball = true;
            }
            if (score <= poorFastball) {
                hasPoorFastball = true;
            }
        }
        if (pitch == 2 || pitch == 6 || pitch == 1) {
            if (movement >= goodMovement) {
                movementCount++;
            }
            if (score >= goodBreaking) {
                goodBreakingCount++;
            }
        }
        if (score >= goodPitch) {
            goodCount++;
        }
        if (score >= greatPitch) {
            greatCount++;
        }
    }
    if (hasGreatFastball) {
        mask |= 0x802;
    }
    if (hasGoodFastball && movementCount > 0) {
        mask |= 0x80;
    }
    if (hasPoorFastball && goodBreakingCount > 0) {
        mask |= 0x10C;
    }
    if (goodCount > 2) {
        mask |= 0x1000;
    }
    if (greatCount > 0 && pitcher->Get(PLAYERATTRIB_STARPOWER) > 4) {
        mask |= 0x20;
    }
    mask |= StrikeoutsPerNineToMask(GetStrikeoutsPerNine());
    mask |= WalksPerNineToMask(GetWalksPerNine());
    if (team->IsCloser(playerID)) {
        float saves = team->GetSeasonPitchingStat(PITCHING_SAVES, (unsigned char)pitcher->mByte70C);
        float losses = team->GetSeasonPitchingStat(PITCHING_LOSSES, (unsigned char)pitcher->mByte70C);
        float ratio = losses > 0.0f ? saves / losses : saves;
        if (saves + losses >= 10.0f) {
            if (ratio >= 8.0f) {
                mask |= 0x4000;
            } else if (ratio >= 6.0f) {
                mask |= 0x2000;
            } else {
                mask |= 0x10;
            }
        }
    }
    return mask;
}

// The pitcher's height in inches and weight in pounds.
int PlayState::GetPitcherSizeMask()
{
    const float tall = 78.0f;
    const float average = 72.0f;
    const float small = 69.0f;
    int mask = 0;
    float height = mPitcher->GetBatterRecordFloat(0);
    const float heavy = 250.0f;
    const float light = 170.0f;
    float weight = mPitcher->GetBatterRecordFloat(1);
    if (height <= small) {
        mask = 2;
    } else if (height >= tall) {
        mask = 1;
    }
    if (weight <= light && height > average) {
        mask |= 0x10;
    } else if (weight >= heavy) {
        mask |= 8;
    }
    return mask;
}

// How many of the pitcher's pitches are rated above 80.
int PlayState::GetGoodPitchCountMask()
{
    cBackend* game = mPitcher->mScene->mBackend;
    int* pitches;
    int* ratings;
    int count = ::GetPitches(game, game->mGame.mState->mTeams, mPitcher->mInt708,
                             game->mGame.mState->GetTeam(mPitcher->mInt708)->GetPlayerAtPosition(POSITION_PITCHER),
                             &pitches, &ratings);
    int good = 0;
    for (int i = 0; i < count; i++) {
        if (ratings[i] > 80) {
            good++;
        }
    }
    if (good == 0) {
        good = 1;
    }
    return GoodPitchCountToMask(good);
}

// How many kinds of pitch the pitcher can throw.
int PlayState::GetPitchCountMask()
{
    cPitchTables::PitchEntry entries[5];
    return PitchCountToMask(GetPitches(entries));
}

// The hand that the pitcher throws with.
int PlayState::GetPitcherHandMask()
{
    return HandToMask(mPitcher->Get(PLAYERATTRIB_THROWS) == 1);
}

// The side that the batter bats from: left, right or both.
int PlayState::GetBatterHandMask()
{
    return BatsToMask(mBatter->mAppearance.mBats);
}

// Whether the batter held back a swing.
int PlayState::GetCheckedSwingMask()
{
    if (!IsBunt()) {
        if (mUnk410) {
            return 4;
        }
        if (mUnk40C) {
            return 1;
        }
        return 2;
    }
    return 0;
}

// How the pitcher aimed at the corners and the edges of the zone.
int PlayState::GetAimMask()
{
    int mask = 0;
    cBallActor* ball = mPitcher->mScene->mBall;
    cPitcherAI* pitcherAI = mPitcher->mScene->mUnk700->mPitcherAI;
    COORD2 aim = pitcherAI->GetAim();
    if (pitcherAI->IsGoodAimOutTargetOut()) {
        return 0x2000;
    }
    int zone = ball->GetZoneIndex(mBatter->IsLeftHandedBatter(), &aim);
    switch (zone) {
    case 0:
        mask = 4;
        break;
    case 1:
        mask = 4;
        break;
    case 2:
        mask = 4;
        break;
    case 3:
        mask = 1;
        break;
    case 4:
        mask = 0x10;
        break;
    case 5:
        mask = 8;
        break;
    case 6:
        mask = 2;
        break;
    case 7:
        mask = 0x22;
        break;
    case 8:
        mask = 0x42;
        break;
    }
    if (pitcherAI->IsOnEdge(&aim)) {
        mask |= 0x1800;
        switch (zone) {
        case 1:
            mask |= 0x180;
            break;
        case 2:
            mask |= 0x600;
            break;
        case 7:
            mask |= 0x80;
            break;
        case 8:
            mask |= 0x400;
            break;
        }
    }
    return mask;
}

// How well the pitch was thrown on the pitch meter.
int PlayState::GetAccuracyMask()
{
    int mask = 0;
    cPitchMeter* meter = mPitcher->mScene->mPitchMeter;
    if (meter->IsPerfect()) {
        mask = 1;
    } else if (meter->IsGoodAccuracy()) {
        mask = 2;
    } else if (meter->IsMistake()) {
        mask = 4;
    }
    return mask;
}

// How the pitcher has done in the last three innings: 1 when the strikes go in and few batters reach
// base, 2 with too many walks.
int PlayState::GetPitcherControlMask()
{
    int mask = 0;
    cTPScene* scene = mPitcher->mScene;
    cPitchLog* log = scene->mBackend->mConditions->mPitchLog;
    int side = scene->GetPlayer(kSlotPitcher)->mInt708;
    int pitchCount = log->GetPlayerPitchCount(mPitcher->mInt704, side);
    if (mUnk2F8[side] > 1 && pitchCount > 20) {
        int hits = 0;
        int walks = 0;
        int batters = 0;
        int balls = 0;
        int strikes = 0;
        for (int i = 0; i < 3; i++) {
            hits += mInningHits[side][i];
            walks += mInningWalks[side][i];
            balls += mInningBalls[side][i];
            strikes += mInningStrikes[side][i];
            batters += mInningBatters[side][i];
        }
        // FAKEMATCH: a second name for the side, so that it gets a register of its own from here on.
        int team = side;
        float strikePart = (float)strikes / (float)(balls + strikes);
        float onBasePart = (float)(walks + hits) / (float)batters;
        int manyWalks = mIsStarter[team] ? 4 : 3;
        if (walks >= manyWalks) {
            mask = 2;
        } else if (strikePart > 0.7f && mUnk2F8[team] > 3 && onBasePart < 0.33f) {
            mask = 1;
        }
    }
    return mask;
}

// How long the pitcher can last. Starters and relievers have lines of their own.
int PlayState::GetStaminaMask()
{
    cInGameState* state = mPitcher->mScene->mBackend->mGame.mState;
    cInGameTeam* team = state->GetTeam(state->mState.GetFieldingSide());
    float stamina = mPitcher->GetPitcherNormalized(PITCHATTRIB_STAMINA);
    if (team->IsStarter(mPitcher->mInt704)) {
        return StarterStaminaToMask(stamina);
    }
    return RelieverStaminaToMask(stamina);
}

// The inning.
int PlayState::GetInningBit()
{
    return InningToBit(mInning);
}

// The recording of the home team's name.
int PlayState::GetHomeTeamName()
{
    return mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->mTeamInfo.ReadInt(2, 0);
}

// The recording of the visiting team's name.
int PlayState::GetAwayTeamName()
{
    return mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->mTeamInfo.ReadInt(2, 0);
}

// Whether the batter's name was recorded.
int PlayState::GetBatterHasNameMask()
{
    return HasRecordedNameToMask(HasNoRecordedName(mBatter));
}

// Whether the game is part of a franchise.
int PlayState::GetFranchiseMask()
{
    int mask = 2;
    if (cFESettings::Get()->IsFranchise()) {
        mask = 1;
    }
    return mask;
}

// Whether a player's name was recorded.
int PlayState::GetHasNameMask(cPlayer* player)
{
    if (player) {
        return HasRecordedNameToMask(HasNoRecordedName(player));
    }
    return 0;
}

// The position that a player has in the field.
int PlayState::GetPositionMask(cPlayer* player)
{
    int position = -1;
    if (player) {
        position = player->mInt460;
    }
    return PositionToMask(position);
}

// Whether a player is the pitcher, the catcher or one of the other fielders.
int PlayState::GetPositionGroupMask(cPlayer* player)
{
    int position = -1;
    if (player) {
        position = player->mInt460;
    }
    return PositionGroupToMask(position);
}

// The recording of a player's name, or 0 for nobody. Unlike the batter's and the pitcher's it is not
// moved down.
int PlayState::GetPlayerName(cPlayer* player)
{
    int name = 0;
    if (player) {
        name = player->Get(PLAYERATTRIB_AUDIOID);
    }
    return name;
}

// How good a fielder a player is.
int PlayState::GetFieldingMask(cPlayer* player)
{
    int mask = 0;
    if (player) {
        float fielding = player->GetNormalized(PLAYERATTRIB_FIELDING);
        mask = PlayerRatingToMask(fielding);
    }
    return mask;
}

// What the play means for the score.
int PlayState::GetScoreSituationMask()
{
    return ScoreSituationToMask(this);
}

// What kind of bunt the batter laid down.
int PlayState::GetBuntMask()
{
    return BuntToMask(this);
}

// The pitcher's hand and the batter's together.
int PlayState::GetHandsMask()
{
    cTPScene* scene = mPitcher->mScene;
    cPlayer* batter = scene->GetCurrentBatter();
    cPlayer* pitcher = scene->GetLineupPlayer(scene->mBackend->mGame.mState->mState.GetFieldingSide(),
                                              POSITION_PITCHER);
    int pitcherHand = PlayerHandToMask(pitcher);
    int batterHand = PlayerHandToMask(batter);
    int mask = 0;
    if (pitcherHand == 1 && batterHand == 1) {
        mask = 4;
    } else if (pitcherHand == 1 && batterHand == 2) {
        mask = 8;
    } else if (pitcherHand == 2 && batterHand == 1) {
        mask = 2;
    } else if (pitcherHand == 2 && batterHand == 2) {
        mask = 1;
    }
    return mask;
}

// The recording of the name of the team at bat.
int PlayState::GetBattingTeamName()
{
    return mPitcher->mScene->mBackend->mGame.mState->GetTeam(mBattingSide)->mTeamInfo.ReadInt(2, 0);
}

// How many innings are left.
int PlayState::GetInningsLeftMask()
{
    return InningsLeftToMask(mInning, mPitcher->mScene->mBackend->mSettings->mInningLimit);
}

// The batter's walks of the season, when they have just reached a round number.
int PlayState::GetBatterWalkMilestoneBit()
{
    int walks = mBatter->GetSeasonBattingSplitStat(BATTING_WALKS, ALL_STAT_SPLITS);
    int bit = 0;
    if (walks == 175) {
        bit = 8;
    } else if (walks == 150) {
        bit = 4;
    } else if (walks == 125) {
        bit = 2;
    } else if (walks == 100) {
        bit = 1;
    }
    return bit;
}

// The pitcher's walks of the season, when they have just reached a round number.
int PlayState::GetPitcherWalkMilestoneBit()
{
    int walks = mPitcher->GetSeasonPitchingSplitStat(PITCHING_WALKS, ALL_STAT_SPLITS);
    int bit = 0;
    if (walks == 100) {
        bit = 0x40;
    } else if (walks == 90) {
        bit = 0x20;
    } else if (walks == 80) {
        bit = 0x10;
    } else if (walks == 70) {
        bit = 8;
    } else if (walks == 60) {
        bit = 4;
    } else if (walks == 50) {
        bit = 2;
    } else if (walks == 40) {
        bit = 1;
    }
    return bit;
}

// How many whole innings have gone by without a hit: a bit for each number of them.
int PlayState::GetHitlessInningsMask()
{
    int mask = 0;
    if (mHitlessHalfInnings > 1) {
        mask = 1 << ((mHitlessHalfInnings >> 1) - 1);
    }
    return mask;
}

// How the outing of a starting pitcher who leaves went: a good one that lasted until late with no
// more than three runs allowed, a bad one that leaves the team behind, or neither.
int PlayState::GetStarterOutingMask()
{
    int mask = 2;
    cBackend* game = mPitcher->mScene->mBackend;
    int inningLimit = game->mSettings->mInningLimit;
    int runs = game->mGame.mState->GetTeam(mPitcher->mInt708)->GetRuns();
    int otherRuns = game->mGame.mState->GetTeam(mPitcher->mInt708 == 0)->GetRuns();
    int lateInning = (int)(inningLimit * 0.66f);
    if (mOutgoingIsStarter) {
        if (mOutgoingRuns <= 3 && mInning >= lateInning && runs >= otherRuns) {
            mask = 1;
        } else if (mOutgoingRuns > 3 && runs < otherRuns) {
            mask = 4;
        }
    }
    return mask;
}

// The pitches that the pitcher has thrown too many of in a row.
int PlayState::GetRepeatedPitchMask()
{
    int mask = 0;
    if (mUnk60[0] >= 2) {
        mask |= 0x1000000;
    }
    if (mUnk60[1] > 1) {
        mask |= 0x2000000;
    }
    if (mUnk60[2] > 1) {
        mask |= 0x4000000;
    }
    if (mUnk284 > 2) {
        mask |= 0x800000;
    }
    return mask;
}

// What a line about the batter takes where one about the pitcher takes the mask above. Always 0.
int PlayState::GetBatterPitchMask()
{
    return 0;
}

// What the lines about a second or third run and about a double play take. Always 0.
int PlayState::GetEmptyRunsMask()
{
    return 0;
}

// Four ballparks have a mask of their own.
int PlayState::GetBallparkMask()
{
    int ballpark = mPitcher->mScene->mBackend->mConditions->mPark;
    int mask = 2;
    if (ballpark == 10 || ballpark == 25 || ballpark == 39 || ballpark == 30) {
        mask = 1;
    }
    return mask;
}

// How fast the batter runs.
int PlayState::GetSpeedMask()
{
    return BatterSpeedToMask(mBatter->GetNormalized(PLAYERATTRIB_SPEED));
}

// How well the batter bunts.
int PlayState::GetBuntingMask()
{
    return BuntingToMask(mBatter->GetNormalized(PLAYERATTRIB_BUNTING));
}

// How often the batter has struck out in this game.
int PlayState::GetBatterStrikeoutsMask()
{
    return BatterStrikeoutsToMask(mBatter->GetBattingSplitStat(BATTING_STRIKEOUTS, ALL_STAT_SPLITS, STATS_THIS_GAME));
}

// The batter's strikeouts of the season, when they have just reached a round number.
int PlayState::GetBatterStrikeoutMilestoneMask()
{
    return StrikeoutMilestoneToMask(mBatter->GetSeasonBattingSplitStat(BATTING_STRIKEOUTS, ALL_STAT_SPLITS));
}

// How often the batter has been at bat in this game.
int PlayState::GetAtBatsMask()
{
    return AtBatsToMask(mBatter->GetBattingSplitAverage(BATTING_AT_BATS, ALL_STAT_SPLITS, STATS_THIS_GAME));
}

// How many hits the batter has in this game.
int PlayState::GetHitsMask()
{
    return HitsToMask(mBatter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME));
}

// The home runs that the batter has hit in this game.
int PlayState::GetBatterHomeRuns()
{
    return mBatter->GetBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// The runs that the batter has batted in in this game.
int PlayState::GetBatterRunsBattedIn()
{
    return mBatter->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// The singles that the batter has hit in this game.
int PlayState::GetBatterSingles()
{
    return mBatter->GetBattingSplitStat(BATTING_SINGLES, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// The doubles that the batter has hit in this game.
int PlayState::GetBatterDoubles()
{
    return mBatter->GetBattingSplitStat(BATTING_DOUBLES, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// The triples that the batter has hit in this game.
int PlayState::GetBatterTriples()
{
    return mBatter->GetBattingSplitStat(BATTING_TRIPLES, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// The bases that the batter has stolen in this game.
int PlayState::GetBatterSteals()
{
    return mBatter->GetBattingStat(BATTING_STEALS, STATS_THIS_GAME);
}

// The runs that the batter has scored in this game.
int PlayState::GetBatterRuns()
{
    return mBatter->GetBattingStat(BATTING_RUNS, STATS_THIS_GAME);
}

// The batter's walks in this game, read out as a number.
int PlayState::GetBatterWalks()
{
    return mBatter->GetBattingSplitStat(BATTING_WALKS, ALL_STAT_SPLITS, STATS_THIS_GAME);
}

// The batter's hits in this game, read out as a number.
int PlayState::GetBatterHits()
{
    return RoundToInt(mBatter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME));
}

// How many batters the pitcher strikes out in nine innings.
int PlayState::GetStrikeoutsPerNine()
{
    return RoundToInt(mPitcher->GetSeasonPitchingAverage(PITCHING_STRIKEOUTS_PER_NINE));
}

// How many batters the pitcher walks in nine innings.
int PlayState::GetWalksPerNine()
{
    return RoundToInt(mPitcher->GetSeasonPitchingAverage(PITCHING_WALKS_PER_NINE));
}

// The games that the pitcher has won this season.
int PlayState::GetPitcherWins()
{
    return mPitcher->GetSeasonPitchingStat(PITCHING_WINS);
}

// The games that the pitcher has lost this season.
int PlayState::GetPitcherLosses()
{
    return mPitcher->GetSeasonPitchingStat(PITCHING_LOSSES);
}

// The innings that the pitcher has thrown this season.
int PlayState::GetPitcherInnings()
{
    return mPitcher->GetSeasonPitchingStat(PITCHING_INNINGS);
}

// The batters that the pitcher has struck out this season.
int PlayState::GetPitcherSeasonStrikeouts()
{
    return mPitcher->GetSeasonPitchingSplitStat(PITCHING_STRIKEOUTS, ALL_STAT_SPLITS);
}

// What the batters who face this pitcher hit, read out as a number such as 275.
int PlayState::GetOpponentAverage()
{
    return RoundAverage(mPitcher->GetSeasonPitchingSplitAverage(PITCHING_OPPONENT_AVERAGE, ALL_STAT_SPLITS));
}

// What the batters who face this pitcher hit, in steps.
int PlayState::GetOpponentAverageMask()
{
    return OpponentAverageToMask(mPitcher->GetSeasonPitchingSplitAverage(PITCHING_OPPONENT_AVERAGE, ALL_STAT_SPLITS));
}

// How many batters the pitcher has struck out in this game.
int PlayState::GetPitcherStrikeoutsMask()
{
    return PitcherStrikeoutsToMask(mPitcher->GetPitchingSplitStat(PITCHING_STRIKEOUTS, ALL_STAT_SPLITS, STATS_THIS_GAME));
}

// The game keeps no awards, arm angles or years in the league. These lines are never said.
int PlayState::GetCyYoungAwards()
{
    return 0;
}

// The angle of the pitcher's arm, as GetCyYoungAwards.
int PlayState::GetArmAngle()
{
    return 0;
}

// The pitcher's awards for relief pitching, as GetCyYoungAwards.
int PlayState::GetReliefAwards()
{
    return 0;
}

// The pitcher's years in the league, as GetCyYoungAwards.
int PlayState::GetYearsInLeague()
{
    return 0;
}
