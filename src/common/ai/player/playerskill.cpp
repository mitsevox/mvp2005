// playerskill.cpp: how much the difficulty helps or hinders a player, and after that the parts of a
// player that keep their statistics, their ratings and their running.
// File: the name is ours. A new source file starts between GetEffectiveStamina and
// CreditFieldingChance: the class name of cSkillTunables lies between their constants (0x805D9C2C),
// and GCC 2.95 writes a header's strings where the header is first read. Built inside
// player_all.cpp, after playerpitcher.cpp. Where the next file starts is open, so everything up to
// the end of the object is kept here.
#include "common/ai/general/gameevent.h"
#include "common/ai/general/skilltunables.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "common/frontend/fesettings.h"
#include "gamelib/gamelib.h"

// The difficulty the player's team plays at: its user's choice, or the game's when nobody controls
// it. Batting practice is always on Pro.
int cPlayer::GetDifficulty()
{
    if (mScene->mMode == 1)
        return 1;
    if (mScene->GetControllerSlot(mInt708) == -1)
        return mScene->GetRules()->mDifficulty;
    return mScene->mBackend->mSettings->GetDifficulty(mInt708);
}

// The difficulty this player gives a user: the other team's choice when nobody controls this one.
int cPlayer::GetUserDifficulty()
{
    if (mScene->mMode == 1)
        return 1;
    if (mScene->GetControllerSlot(mInt708) != -1)
        return GetDifficulty();
    int side = mInt708;
    if (side == 0)
        side = 1;
    else if (side == 1)
        side = 0;
    return mScene->mBackend->mSettings->GetDifficulty(side);
}

// How much help the user gets in lining up a fielder.
float cPlayer::GetUserAssistTime()
{
    float time = cSkillTunables::GetUserAssistTime(GetDifficulty());
    return time;
}

// How hard a fielder nobody controls throws.
float cPlayer::GetCPUFielderThrowPower()
{
    float power = cSkillTunables::GetCPUFielderThrowPower(GetUserDifficulty());
    return power;
}

// Credits the player with a chance to make an out in the field.
void cPlayerStatistics::CreditFieldingChance()
{
    cFieldingChanceEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
}

// Credits the player with putting runner out.
void cPlayerStatistics::CreditPutOut(cPlayer* runner)
{
    cPutOutEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    data.SetRunner(runner->mInt460);
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    CreditFieldingChance();
}

// Credits the player with an assist on the out fielder made on runner.
void cPlayerStatistics::CreditAssist(cPlayer* runner, cPlayer* fielder)
{
    cAssistEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    data.SetRunner(runner->mInt460);
    data.SetPutOutFielder(fielder->mInt460);
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    CreditFieldingChance();
}

// Charges the player with an error that let runner reach a base.
void cPlayerStatistics::ChargeError(cPlayer* runner)
{
    cErrorEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    data.SetRunner(runner->mInt460);
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    CreditFieldingChance();
}

// Charges the pitcher with a wild pitch that let a runner move up.
void cPlayerStatistics::ChargeWildPitch(cPlayer* runner)
{
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, STATEVENT_PITCH_WILD, 0, 0, 0);
}

// Charges the catcher with a passed ball that let a runner move up.
void cPlayerStatistics::ChargePassedBall(cPlayer* runner)
{
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, STATEVENT_PITCH_PASSEDBALL, 0, 0, 0);
}

// Finds the columns of one of the pitcher's five pitches, by its place in their row or by its type.
// Returns 0 when they don't throw it.
int cPlayerRatings::FindPitch(const int* index, const int* type, cPitchColumns* pitch)
{
    const cPitchColumns columns[5] = {
        { -1, PITCHATTRIB_FASTBALL_CONTROL, PITCHATTRIB_FASTBALL_MOVEMENT,
          PITCHATTRIB_FASTBALL_VELOCITY, PITCHATTRIB_FASTBALL_DESCRIPTION, 0 },
        { PITCHATTRIB_PITCH2_TYPE, PITCHATTRIB_PITCH2_CONTROL, PITCHATTRIB_PITCH2_MOVEMENT,
          PITCHATTRIB_PITCH2_VELOCITY, PITCHATTRIB_PITCH2_DESCRIPTION, 1 },
        { PITCHATTRIB_PITCH3_TYPE, PITCHATTRIB_PITCH3_CONTROL, PITCHATTRIB_PITCH3_MOVEMENT,
          PITCHATTRIB_PITCH3_VELOCITY, PITCHATTRIB_PITCH3_DESCRIPTION, 2 },
        { PITCHATTRIB_PITCH4_TYPE, PITCHATTRIB_PITCH4_CONTROL, PITCHATTRIB_PITCH4_MOVEMENT,
          PITCHATTRIB_PITCH4_VELOCITY, PITCHATTRIB_PITCH4_DESCRIPTION, 3 },
        { PITCHATTRIB_PITCH5_TYPE, PITCHATTRIB_PITCH5_CONTROL, PITCHATTRIB_PITCH5_MOVEMENT,
          PITCHATTRIB_PITCH5_VELOCITY, PITCHATTRIB_PITCH5_DESCRIPTION, 4 }
    };
    int found = 0;
    if (index) {
        *pitch = columns[*index];
        found = 1;
    } else if (type) {
        for (int i = 0; i <= 4; i++) {
            int thrown;
            if (i == 0)
                thrown = 15;
            else
                thrown = GetPitcherRating(columns[i].mType);
            if (thrown == *type) {
                *pitch = columns[i];
                found = 1;
                break;
            }
        }
    }
    return found;
}

// A batting count of the player: this game's, the season's or another set's.
int cPlayerRatings::GetBattingStat(int category, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetBattingStat(category, (unsigned char)player->mByte70C, split);
}

// The same for a pitching count.
int cPlayerRatings::GetPitchingStat(int category, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetPitchingStat(category, (unsigned char)player->mByte70C, split);
}

// A pitching average of the player from one of the sets.
float cPlayerRatings::GetPitchingAverage(int category, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetPitchingAverage(category, (unsigned char)player->mByte70C, split);
}

// A pitching count against left-handed or right-handed batters, or against both.
int cPlayerRatings::GetPitchingSplitStat(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetPitchingSplitStat(category, (unsigned char)player->mByte70C, group, split);
}

// A pitching average against left-handed or right-handed batters, or against both.
float cPlayerRatings::GetPitchingSplitAverage(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetPitchingSplitAverage(category, (unsigned char)player->mByte70C, group, split);
}

// A batting count against left-handed or right-handed pitchers, or against both.
int cPlayerRatings::GetBattingSplitStat(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetBattingSplitStat(category, (unsigned char)player->mByte70C, group, split);
}

// A batting average against left-handed or right-handed pitchers, or against both.
float cPlayerRatings::GetBattingSplitAverage(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetBattingSplitAverage(category, (unsigned char)player->mByte70C, group, split);
}

// A batting count of the season, with this game counted in.
int cPlayerRatings::GetSeasonBattingStat(int category)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonBattingStat(category, (unsigned char)player->mByte70C);
}

// A pitching count of the season, with this game counted in.
int cPlayerRatings::GetSeasonPitchingStat(int category)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonPitchingStat(category, (unsigned char)player->mByte70C);
}

// A pitching average of the season, with this game counted in.
float cPlayerRatings::GetSeasonPitchingAverage(int category)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonPitchingAverage(category, (unsigned char)player->mByte70C);
}

// A pitching count of the season against one hand or both, with this game counted in.
int cPlayerRatings::GetSeasonPitchingSplitStat(int category, int group)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonPitchingSplitStat(category, (unsigned char)player->mByte70C, group);
}

// A pitching average of the season against one hand or both, with this game counted in.
float cPlayerRatings::GetSeasonPitchingSplitAverage(int category, int group)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonPitchingSplitAverage(category, (unsigned char)player->mByte70C, group);
}

// A batting count of the season against one hand or both, with this game counted in.
int cPlayerRatings::GetSeasonBattingSplitStat(int category, int group)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonBattingSplitStat(category, (unsigned char)player->mByte70C, group);
}

// A batting average of the season against one hand or both, with this game counted in.
float cPlayerRatings::GetSeasonBattingSplitAverage(int category, int group)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->GetSeasonBattingSplitAverage(category, (unsigned char)player->mByte70C, group);
}

// The rating with the menu's override, the minor-league boost and the team's own change applied.
int cPlayerRatings::Get(int attribute)
{
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int value = team->mPlayers.mPlayerRatings.DatabaseExtendedMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    return value;
}

// A batting rating against a left- or right-handed pitcher, with the menu's override, the minor-league
// boost and the team's own change applied.
int cPlayerRatings::GetBatterRating(int attribute, int hand)
{
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int value = team->GetHandRating(attribute, (unsigned char)mPlayer->mByte70C, hand);
    gAttributeOverride.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    return value;
}

// Copies the requested part of the player's name from the roster entry.
char* cPlayerRatings::CopyRosterName(int part, char* output)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->mPlayers.mPlayerRatings.DatabaseExtendedMainRowIndex::ReadText(part, (unsigned char)player->mByte70C, output);
}

// Reads the selected floating-point value from the batter roster collection.
float cPlayerRatings::GetBatterRecordFloat(int category)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->mPlayers.mPlayerRatings.DatabaseExtendedMainRowIndex::ReadFloat(category, (unsigned char)player->mByte70C);
}

// A pitching rating with the same changes applied.
int cPlayerRatings::GetPitcherRating(int attribute)
{
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int value = team->mPlayers.mPitcherRatings.DatabaseAuxiliaryMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    return value;
}

// Reads the selected floating-point value from the pitcher roster collection.
float cPlayerRatings::GetPitcherRecordFloat(int category)
{
    cPlayer* player = mPlayer;
    cInGameTeam* team = &player->mScene->mBackend->mGame.mState->mTeams[player->mInt708];
    return team->mPlayers.mPitcherRatings.DatabaseAuxiliaryMainRowIndex::ReadFloat(category, (unsigned char)player->mByte70C);
}

// GetBatterRating as a fraction of the most the column can hold.
float cPlayerRatings::GetBatterNormalized(int attribute, int hand)
{
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int value = team->GetHandRating(attribute, (unsigned char)mPlayer->mByte70C, hand);
    gAttributeOverride.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    return NormalizeDatabaseFieldValue(team->mPlayers.mHandRatings[hand], attribute, value);
}

// Get as a fraction of the most the column can hold.
float cPlayerRatings::GetNormalized(int attribute)
{
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int value = team->mPlayers.mPlayerRatings.DatabaseExtendedMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    return NormalizeDatabaseFieldValue(&team->mPlayers.mPlayerRatings, attribute, value);
}

// GetPitcherRating as a fraction of the most the column can hold.
float cPlayerRatings::GetPitcherNormalized(int attribute)
{
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int value = team->mPlayers.mPitcherRatings.DatabaseAuxiliaryMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    return NormalizeDatabaseFieldValue(&team->mPlayers.mPitcherRatings, attribute, value);
}

void cPlayerRunner::Reset()
{
    mLateTagTime = 0.0f;
    mFlag04_0 = 0;
    mFlag04_1 = 0;
    mFlag04_2 = 0;
    mFlag04_3 = 0;
    mLateSafeTime = 0.0f;
    mSafeTime = 0.0f;
    mFloat48 = 0.0f;
    mLateOutTime = 0.0f;
    mLateOutBase = -1;
    mLateOutFielder = 0;
    mLateSafeBase = -1;
    mCallBlown = 0;
    mInt3C = -1;
    mTargetBase = -1;
    mTagUpBase = -1;
    mInt5B4 = 26;
    mInt30 = -1;
    mInt2C = -1;
    mInt40 = -1;
    mInt44 = 0;
    mFloat4C = 1.0f;
    mTunables50 = GetBlownCallTunables();
}

// Reloads the movement multiplier from this player's adjusted rating.
void cPlayerRunner::RefreshRunScale()
{
    mFloat4C = mPlayer->GetNormalized(13);
}

// Saves the base calculated for this runner and the requested state bit.
void cPlayerRunner::SaveCurrentBase(bool enabled)
{
    mInt2C = mPlayer->GetForceBase(0);
    mFlag04_2 = enabled;
}

// Notes the base the runner has to touch before moving on. Clearing it means they have, and the
// game's listeners are told they tagged up.
void cPlayerRunner::SetTagUpBase(int base)
{
    if (base == -1 && mTagUpBase >= 0 && mTagUpBase <= 2 && !mFlag04_2) {
        cRunnerTaggedUpEvent event(mPlayer, mTagUpBase);
        RaiseEvent(&mPlayer->mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    mTagUpBase = base;
}

// The base after the runner's current slot or after its active target.
int cPlayerRunner::GetNextBase(bool fromSlot)
{
    return NextBase(fromSlot ? GetOwnBase() : mTargetBase);
}

inline int cPlayerRunner::GetOwnBase()
{
    return RunnerSlotToBase(mPlayer->mSlot);
}

// Tests the home-base animation while both of the batter-runner's base indices are home.
int cPlayerRunner::IsBatterAnimationAtHome()
{
    int active = 0;
    if (mPlayer && mPlayer->mSlot == 9) {
        cPlayerRunner& movement = *mPlayer;
        if (movement.mTargetBase == 0 && movement.mInt30 == 0 && IsAnimationCode15(mPlayer, 0))
            active = 1;
    }
    return active;
}

// Whether the runner is off the bases: they have scored or are out.
int cPlayerRunner::IsDoneRunning()
{
    return HasScored() || IsOut();
}

// Whether the runner is part of the play. The batter only becomes one when the ball is in play, they
// have been given first base, or they have started to run.
int cPlayerRunner::IsLiveRunner()
{
    if (mFlag04_2 || IsDoneRunning() || mPlayer->mModelNoPose)
        return 0;
    if (mPlayer->mSlot == 9) {
        cUmpireAI* umpire = mPlayer->mScene->mUnk700->mUmpireAI;
        if (!umpire->GetBallPutInPlay() && !umpire->GetBatterAwardedFirst()
            && !mPlayer->mScene->mUnk700->GetBatterRunning())
            return 0;
    }
    return 1;
}

// An eligible runner can be tracked once it has a base or leaves the home-base animation.
int cPlayerRunner::CanTrackBase()
{
    int canTrack;
    if (IsLiveRunner()) {
        canTrack = 1;
        if (mTagUpBase == -1)
            canTrack = !IsBatterAnimationAtHome();
    } else {
        canTrack = 0;
    }
    return canTrack;
}

// Whether a throw to get the runner still makes sense: they are not safe yet, or have been for less
// than 0.4 seconds.
int cPlayerRunner::CanStillBeOut()
{
    if ((CanTrackBase() == 1 || IsDoneRunning()) && !mFlag04_2) {
        float safeTime = mSafeTime;
        if (safeTime <= 0.0f)
            return 1;
        const float grace = 0.4f;
        float elapsed = mPlayer->mScene->GetFrameTime() - safeTime;
        if (elapsed < grace)
            return 1;
    }
    return 0;
}

// Tests tracking eligibility before asking whether the AI has a base command.
bool cPlayerRunner::CanBePutOut()
{
    if (CanTrackBase()) {
        if (mSafeTime == 0.0f || mInt30 != mInt3C) {
            if (mInt40 == -1) {
                cPlayer& runner = (cPlayer&)*this;
                return mPlayer->mScene->mUnk700->mRunnerAI->HasBaseCommand(&runner) == false;
            }
        }
    }
    return false;
}

// Whether it is worth chasing the runner: they are more than 20 feet from any base, or 10 from one
// that is not their own; the ball is nearer that base than they are; or another runner is going for
// the same base. The other runner's distance is measured into the wrong variable, so it always
// passes the test against 20 feet.
int cPlayerRunner::CanBeChased()
{
    if (CanBePutOut()) {
        const float farDistance = 240.0f * 240.0f;
        const float nearDistance = 120.0f * 120.0f;
        float distance = 0.0f;
        int base = mInt30;
        int nearest = mPlayer->GetNearestBase(&distance);
        float ballDistance = FlatDistanceSquared(mPlayer->mScene->mBall->mPosition,
                                                 kBasePositions[nearest]);
        float runnerDistance = FlatDistanceSquared(mPlayer->mPosition, kBasePositions[nearest]);
        if (base != nearest && distance > nearDistance)
            return 1;
        if (distance > farDistance)
            return 1;
        if (ballDistance < runnerDistance)
            return 1;
        if (IsAnimationCode16(mPlayer, 0) == 1)
            return 1;
        cRunnerAI* runners = mPlayer->mScene->mUnk700->mRunnerAI;
        for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner;
             runner = runners->GetRunnerBehind(runner, 0)) {
            cPlayerRunner& other = *runner;
            if (&other != this) {
                int otherBase = other.mInt30;
                float otherDistance = 0.0f;
                int otherNearest = runner->GetNearestBase(&distance);
                if (otherNearest == nearest && otherBase == nearest && otherDistance < farDistance)
                    return 1;
            }
        }
    }
    return 0;
}

// Marks the player as running or not. When it is the batter, the club's record of who is on first
// is brought up to date with them and the pitcher they face.
void cPlayerRunner::SetRunningFlag(bool enabled)
{
    if (RunnerSlotToBase(mPlayer->mSlot) >= 0 && enabled != mFlag04_0) {
        cTPScene* scene = mPlayer->mScene;
        if (scene) {
            cPlayer* pitcher =
                scene->GetLineupPlayer(cBackend::GetOtherSide(mPlayer->mInt708), 0);
            if (pitcher) {
                cInGameState* game = scene->mBackend->mGame.mState;
                if (game && mPlayer->mSlot == 9) {
                    int earned = enabled != 0;
                    int pitcherIndex = pitcher->mByte70C;
                    game->SetBaseRunner((FieldBase)RunnerSlotToBase(9), mPlayer->mByte70C,
                                        pitcherIndex, earned);
                }
            }
        }
    }
    mFlag04_0 = enabled;
}

// The base where a fielder with the ball puts this runner out without a tag: the one they must go
// back and touch, or the next one when every runner behind them has to come on. -1 for none.
int cPlayerRunner::GetForceBase(int beforeContact)
{
    int base = -1;
    if (!mFlag04_2 && mPlayer && (mPlayer->mSlot >= 9 && mPlayer->mSlot <= 12)) {
        cUmpireAI* umpire = mPlayer->mScene->mUnk700->mUmpireAI;
        int running = 0;
        if (beforeContact || umpire->GetBallPutInPlay()
            || mPlayer->mScene->mUnk700->GetBatterRunning())
            running = 1;
        if (running) {
            if (mTagUpBase >= 0 && mTagUpBase <= 2) {
                base = mTagUpBase;
            } else {
                int next = RunnerSlotToBase(mPlayer->mSlot + 1);
                if (mTargetBase >= next) {
                    base = -1;
                } else if (mPlayer->mSlot == 9) {
                    base = next;
                } else {
                    cRunnerAI* runners = mPlayer->mScene->mUnk700->mRunnerAI;
                    cPlayer* runner = runners->GetRunnerBehind(mPlayer, 1);
                    while (runner && !runner->mFlag04_2) {
                        if (runner->mSlot == 9) {
                            base = next;
                            break;
                        }
                        runner = runners->GetRunnerBehind(runner, 1);
                    }
                }
            }
        }
    }
    return base;
}

// Sets a time for the runner action relative to the current frame.
void cPlayerRunner::SetTimedRunAction(float delay)
{
    mFloat48 = mPlayer->mScene->GetFrameTime() + delay;
}

// Asks the runner AI which base this player can advance to.
int cPlayerRunner::GetAdvanceBase()
{
    return mPlayer->mScene->mUnk700->mRunnerAI->GetAdvanceBase(mPlayer);
}

// The runner side of the player-to-player movement hook is empty in retail.
void cPlayerRunner::OnThrowPassesNear()
{
}

// Records the runner's target base and tells the AI manager about the change.
extern "C" void SetRunnerTargetBaseAndNotify(cPlayerRunner* movement, int base, int update)
{
    movement->mTargetBase = base;
    movement->SetTargetBase(base, update);
    cPlayer* player = movement->mPlayer;
    player->mScene->mUnk700->OnRunnerBaseEvent(player, base, 7);
}

// Tells the game's listeners that the runner is at a base, how they got there, and how long ago when
// the umpire's call on it was late.
void cPlayerRunner::RaiseReachedBase(int base, int oldBase)
{
    int how;
    switch (mInt5B4) {
    case 0:
    case 3:
    case 7:
    case 26:
        how = 6;
        break;
    case 1:
    case 2:
    case 4:
    case 19:
    case 20:
    default:
        how = 6;
        break;
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        how = 5;
        break;
    case 17:
        how = 4;
        break;
    case 18:
        how = 2;
        break;
    }
    cRunnerReachedBaseEvent event;
    event.Set(base, mPlayer, how, mTargetBase != oldBase);
    cPlayerRunner& movement = *mPlayer;
    if (movement.mLateOutTime != 0.0f)
        event.SetCallDelay(mPlayer->mScene->GetFrameTime() - movement.GetLateOutPlayTime());
    else if (movement.mLateTagTime != 0.0f)
        event.SetCallDelay(mPlayer->mScene->GetFrameTime() - movement.GetLateTagPlayTime());
    RaiseEvent(&mPlayer->mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
}

// Looks ahead for a tracked runner assigned the requested base.
int cPlayerRunner::HasRunnerAheadForBase(int base)
{
    cPlayer* runner = mPlayer->mScene->mUnk700->mRunnerAI->FindRunnerAhead(mPlayer, false);
    int found = 0;
    while (runner != 0) {
        cPlayerRunner& other = *runner;
        if (other.IsLiveRunner() && other.mInt3C == base) {
            found = 1;
            break;
        }
        runner = mPlayer->mScene->mUnk700->mRunnerAI->FindRunnerAhead(runner, false);
    }
    return found;
}

// Makes base the one the runner goes for, unless a runner ahead has it. For a player who is not on
// the bases it is only noted.
void cPlayerRunner::SetTargetBase(int base, int update)
{
    if (mPlayer->mSlot >= 9 && mPlayer->mSlot <= 12) {
        if (!HasRunnerAheadForBase(base)) {
            int oldBase = mTargetBase;
            mInt3C = base;
            mTargetBase = base;
            if (mPlayer->mSlot == 9 && oldBase == -1 && base == 0)
                mPlayer->RefreshRunRates();
            if (update && oldBase != base)
                RaiseReachedBase(base, oldBase);
        }
    } else {
        mPlayer->mInt730 = base;
    }
}

// Notes that the runner is safe, or no longer is. A runner made safe while the umpire owes a late
// out call has that call made at once.
void cPlayerRunner::SetSafe(bool safe)
{
    if (safe) {
        if (mSafeTime == 0.0f && mLateSafeTime == 0.0f) {
            mSafeTime = mPlayer->mScene->GetFrameTime();
            if (mLateTagTime != 0.0f)
                ShowDebugText(4.0f, 0.1f, 0.8f, "Blown Tag Call");
            if (mLateOutTime != 0.0f)
                mPlayer->mScene->mUnk700->mUmpireAI->ResolveBaseOut(mLateOutBase, mLateOutFielder);
        }
    } else {
        mSafeTime = 0.0f;
    }
}

// The umpire will be late to call the runner safe at base, or no longer owes the call.
void cPlayerRunner::SetLateSafeCall(int pending, int base)
{
    if (pending) {
        if (mLateSafeTime == 0.0f && !mCallBlown) {
            mLateSafeTime = mPlayer->mScene->GetFrameTime() + mTunables50->mTimeWindowSecs;
            mLateSafeBase = base;
            mCallBlown = 1;
        }
    } else {
        mLateSafeTime = 0.0f;
        mLateSafeBase = -1;
    }
}

// Calls the runner safe when the late call is due.
void cPlayerRunner::UpdateLateSafeCall()
{
    if (mLateSafeTime != 0.0f && mPlayer->mScene->GetFrameTime() > mLateSafeTime) {
        SetLateSafeCall(0, -1);
        SetSafe(true);
    }
}

// Returns the first stored run time with the umpire's window applied.
float cPlayerRunner::GetLateSafePlayTime()
{
    if (mLateSafeTime != 0.0f)
        return mLateSafeTime - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// The umpire will be late to see a tag on the runner, or no longer has one to call.
void cPlayerRunner::SetLateTagCall(int pending)
{
    if (pending) {
        if (mLateTagTime == 0.0f && !mCallBlown) {
            mLateTagTime = mPlayer->mScene->GetFrameTime() + mTunables50->mTimeWindowSecs;
            mCallBlown = 1;
        }
    } else {
        mLateTagTime = 0.0f;
    }
}

// Has the umpire rule on the tag when the late call is due, unless the runner is safe by then.
void cPlayerRunner::UpdateLateTagCall()
{
    if (mLateTagTime != 0.0f && mPlayer->mScene->GetFrameTime() > mLateTagTime
        && mSafeTime == 0.0f) {
        mPlayer->mScene->mUnk700->mUmpireAI->RuleTagOut(mPlayer->mScene->mBall->mAttachedPlayer,
                                                        mPlayer);
        SetLateTagCall(0);
    }
}

// Returns the second stored run time with the umpire's window applied.
float cPlayerRunner::GetLateTagPlayTime()
{
    if (mLateTagTime != 0.0f)
        return mLateTagTime - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// The umpire will be late to call the runner out at base, or no longer owes the call.
void cPlayerRunner::SetLateOutCall(int pending, int base, cPlayer* fielder)
{
    if (pending) {
        if (mLateOutTime == 0.0f && !mCallBlown) {
            mLateOutTime = mPlayer->mScene->GetFrameTime() + mTunables50->mTimeWindowSecs;
            mLateOutBase = base;
            mLateOutFielder = fielder;
            mCallBlown = 1;
        }
    } else {
        mLateOutTime = 0.0f;
        mLateOutBase = -1;
        mLateOutFielder = 0;
    }
}

// Calls the runner out when the late call is due.
void cPlayerRunner::UpdateLateOutCall()
{
    if (mLateOutTime != 0.0f && mPlayer->mScene->GetFrameTime() > mLateOutTime) {
        int base = mLateOutBase;
        cPlayer* fielder = mLateOutFielder;
        SetLateOutCall(0, -1, 0);
        mPlayer->mScene->mUnk700->mUmpireAI->ResolveBaseOut(base, fielder);
    }
}

// Returns the third stored run time with the umpire's window applied.
float cPlayerRunner::GetLateOutPlayTime()
{
    if (mLateOutTime != 0.0f)
        return mLateOutTime - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// Clears the timing state and all three runner timers.
void cPlayerRunner::ClearRunTimers()
{
    mCallBlown = 0;
    SetLateOutCall(0, -1, 0);
    SetLateSafeCall(0, -1);
    SetLateTagCall(0);
}

// Stores the move to use when the runner state is next examined.
void cPlayerRunner::SetMoveId(int move)
{
    mInt5B4 = move;
}
