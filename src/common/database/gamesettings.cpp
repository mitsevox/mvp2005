// gamesettings.cpp: the settings of a game, their defaults and their place in a saved game. The file
// and its names are ours.
#include "common/database/gamesettings.h"
#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/frontend/feutil.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"

#include <math.h>
#include <stdio.h>

// EA's letters for a club's uniforms, one for each variant.
static const char gVariantLetters[16] = { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h',
                                          'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p' };

// The names of the game modes and what the scenes play in each.
const char* gGameModeNames[NUM_GAMEMODES] = {
    "Play Now", "Exhibition", "MLB Season", "Batting Practice", "Batting MiniGame2", "Pitching MiniGame",
    "Fielding MiniGm1", "Funny Hats", "Pitch Showdown", "BatPit Duel", "Manager Mode", "Scenario Mode",
    "Dynasty Mode", "Owner Mode", "Network Game", "Preview Stadium", "Tourney1", "Tourney2", "Tourney3",
    "Tourney4", "Tourney5", "Tourney6", "Tourney7", "Tourney8",
};
int gGameModeScenes[NUM_GAMEMODES] = {
    kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBattingPractice,
    kSceneTypeBattingMinigame, kSceneTypePitchingMinigame, kSceneTypeFieldingMinigame,
    kSceneTypeHomeRunShowdown, kSceneTypePitcherShowdown, kSceneTypeDuel, kSceneTypeBaseball,
    kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypePreviewStadium,
    kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball,
    kSceneTypeBaseball, kSceneTypeBaseball, kSceneTypeBaseball,
};

// Finds the variant of a uniform by its letter.
void TextureSetSource::SetVariantLetter(char letter)
{
    for (int i = 0; i < 16; ++i) {
        if (gVariantLetters[i] == letter) {
            mVariantKey = i;
            return;
        }
    }
}

// Writes the number the files of the club go by.
void TextureSetSource::GetTeamName(char* name) const
{
    sprintf(name, "%03d", GetTeamPicture(mSourceKey));
}

// Writes the name of the uniform's texture file.
void TextureSetSource::GetFileName(char* name) const
{
    sprintf(name, "%03d%c.%s", GetTeamPicture(mSourceKey), gVariantLetters[mVariantKey], "gsh");
}

// Writes the club's number and the letter of the uniform.
void TextureSetSource::GetName(char* name) const
{
    sprintf(name, "%03d%c", GetTeamPicture(mSourceKey), gVariantLetters[mVariantKey]);
}

// Writes the name of the uniform's texture file for the players on the field.
void TextureSetSource::GetUniformFileName(char* name) const
{
    sprintf(name, "u%03d%c.%s", GetTeamPicture(mSourceKey), gVariantLetters[mVariantKey], "gsh");
}

// Writes the name of the file with the uniform's lettering.
void TextureSetSource::GetFontFileName(char* name) const
{
    sprintf(name, "f%03d%c.%s", GetTeamPicture(mSourceKey), gVariantLetters[mVariantKey], "gsh");
}

// Starts with the default settings.
cGameSettings::cGameSettings()
{
    Reset(1);
}

// Takes the settings of another game. The controllers and the names of the users stay.
void cGameSettings::CopyFrom(const cGameSettings* settings)
{
    unsigned short names[NUM_CONTROLLERS][MAX_USER_NAME + 1];
    int controllers[2];
    int i;
    for (int side = 0; side < 2; ++side)
        controllers[side] = mControllerSlots[side];
    for (i = 0; i < NUM_CONTROLLERS; ++i) {
        int length = USTR_strlen(mUserNames[i]) + 1;
        if (length > MAX_USER_NAME)
            length = MAX_USER_NAME;
        USTR_strncpy(names[i], mUserNames[i], length);
        names[i][length - 1] = 0;
    }

    *this = *settings;
    SetVolume(0, GetVolume(0));
    SetVolume(3, GetVolume(3));
    SetVolume(1, GetVolume(1));
    SetVolume(4, GetVolume(4));
    SetVolume(2, GetVolume(2));

    for (int side = 0; side < 2; ++side)
        mControllerSlots[side] = controllers[side];
    for (i = 0; i < NUM_CONTROLLERS; ++i)
        SetUserName(i, names[i]);
}

// Gives a tuning setting the same value for every difficulty.
#define SET_ALL_DIFFICULTIES(tuning, value) \
    mTuning[0][tuning] = value;             \
    mTuning[1][tuning] = value;             \
    mTuning[2][tuning] = value;             \
    mTuning[3][tuning] = value

// Puts back the defaults. A game that starts over keeps its volumes and its rumble.
void cGameSettings::Reset(int first)
{
    if (first) {
        mUnk000 = 0;
        SetVolume(0, 0.8f);
        SetVolume(3, 0.8f);
        SetVolume(1, 0.8f);
        SetVolume(4, 0.8f);
        SetVolume(2, 0.8f);
        mSongs = 0xFFFF;
        for (int i = 0; i < NUM_CONTROLLERS; ++i)
            mRumble[i] = 1;
    }

    mMode = 1;
    mUnk10 = 1;
    mDifficulty[0] = 1;
    mDifficulty[1] = 1;
    mInningLimit = 9;
    mInjuries = 1;
    mSuspensions = 1;
    mFieldingErrors = 1;
    mDesignatedHitterRule = 0;
    mStrikeZoneShown = 1;
    mZoneCellsSetting = 1;
    mLandingSpotShown = 1;
    mUnk3C = 1;
    mUnk40 = 0;
    mBatterCard = BATTER_CARD_EITHER;
    mUnk48 = 0;
    mUnk4C = 0;
    mPitchCursorSetting = 2;
    mUnk54 = 1;
    mBattingView = 0;
    mFieldingView = 0;
    mThrowMeterShown = 1;
    mPlayerNamesShown = 1;
    mPlayerIconsShown = 1;
    mReplaySetting = 2;
    mCheckedSwingErrors = 2;
    mHitLineShown = 1;
    mNoMissedSwingReplay = 0;
    mSongBannerPosition[0] = -1;
    mSongBannerPosition[1] = -1;
    mUnk68 = 0;
    mControllerSlots[0] = -1;
    mControllerSlots[1] = -1;
    mSceneType = kSceneTypeBaseball;
    mGameMode = GAMEMODE_PLAYNOW;
    unsigned short noName[1] = { 0 };
    for (int i = 0; i < NUM_CONTROLLERS; ++i)
        SetUserName(i, noName);

    mIsDemo = 0;
    mUnk114 = 0;
    mUnk3C = 1;
    mUnk118 = 1;
    mUnk11C = 1;
    for (int i = 0; i < 2; ++i) {
        mShowdownGoal[i] = 1;
        mUnk15C[i] = 0;
        mUnk164[i] = 0;
        mUnk16C[i] = 1;
        mUnk174[i] = 0;
        mUnk17C[i] = 1;
    }
    mUnk18C = 1;
    mUnk190 = 5;
    mUnk148 = 0;
    mUnk14C = 1;
    mOldFilmShown = 1;
    mShowPitchTrail = 1;
    mUnk188 = 1;

    mScenarioInning = 1;
    mScenarioBottom = 0;
    mScenarioOuts = 0;
    mScenarioBalls = 0;
    mScenarioStrikes = 0;
    mScenarioPitcherStamina[0] = 100;
    mScenarioPitcherStamina[1] = 100;
    mScenarioRuns[0] = 0;
    mScenarioRuns[1] = 0;
    for (int i = 0; i < kScenarioPlayerCount; ++i)
        mScenarioPlayers[i] = 0;

    mUnk230 = 1;
    mTradeDeadline = 1;
    mCpuInitiatedTrades = 1;
    mFairTrades = 1;
    mUsesBudget = 1;
    mBudgetDifficulty = 1;
    mHasOwnerNews = 1;
    mUnk1EC = 1;
    mPlayersTire = 1;
    mUseRatingBoost = 1;
    mUnk1F8 = 0.0f;
    mTuningDifficulty = 1;
    MEM_fill(mTuning, 0xFFFFFFFF, sizeof(mTuning));
    SET_ALL_DIFFICULTIES(TUNING_PITCHMETERSIZE, 50);
    SET_ALL_DIFFICULTIES(TUNING_PITCHSPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_PITCHER_BALL_RATE, 50);
    SET_ALL_DIFFICULTIES(TUNING_USER_PITCHER_FATIGUE, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_PITCHER_FATIGUE, 50);
    SET_ALL_DIFFICULTIES(TUNING_USER_PITCH_CONTROL, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_PITCH_CONTROL, 50);
    SET_ALL_DIFFICULTIES(TUNING_BULLPEN_FATIGUE_RATE, 50);
    SET_ALL_DIFFICULTIES(TUNING_BULLPEN_FATIGUE_GRACE_PERIOD, 50);
    SET_ALL_DIFFICULTIES(TUNING_CONTACT, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_CONTACT, 50);
    SET_ALL_DIFFICULTIES(TUNING_POWER, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_POWER, 50);
    SET_ALL_DIFFICULTIES(TUNING_BUNTING_ABILITY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_BUNTING_ABILITY, 50);
    SET_ALL_DIFFICULTIES(TUNING_FOUL_BALL_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_FOUL_BALL_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_SWING_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_OUTFIELDER_ASSISTED_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_OUTFIELDER_MANUAL_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_OUTFIELDER_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_INFIELDER_ASSISTED_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_INFIELDER_MANUAL_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_INFIELDER_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_USER_THROW_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_THROW_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_USER_THROW_ACCURACY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_THROW_ACCURACY, 50);
    SET_ALL_DIFFICULTIES(TUNING_USER_CATCH_ERRORS, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_CATCH_ERRORS, 50);
    SET_ALL_DIFFICULTIES(TUNING_ACTION_CATCH_RADIUS, 50);
    SET_ALL_DIFFICULTIES(TUNING_BASERUNNING_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_BASERUNNING_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_USER_RUNNER_AGRESSIVENESS, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_RUNNER_AGRESSIVENESS, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_STEAL_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_RUNNER_STEAL_SPEED, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_STEAL_DELAY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_RUNNER_STEAL_DELAY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_STEAL_RATE, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_INJURY_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_PITCHER_INJURY_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_BATTER_INJURY_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_FIELDER_INJURY_FREQUENCY, 50);
    SET_ALL_DIFFICULTIES(TUNING_PITCHING_MINIGAME_DIFFICULTY, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_CATCH_EFFORT, 50);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterFoul, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_Count, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_BeforeFirstPitch, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterBall, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterStrike, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterStrikeOut, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterPitcherIntro, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_StartOfPlay, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_StrikeOut, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_Strike, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterBunt, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_AfterOutInPlay, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_Ball, 100);
    SET_ALL_DIFFICULTIES(SPEECH_FREQ_PitchInitiated, 100);
    SET_ALL_DIFFICULTIES(TUNING_ADVANCE_ALL_PRESSURE, 50);
    SET_ALL_DIFFICULTIES(TUNING_THROW_ERROR_MINOR_THRESHOLD, 50);
    SET_ALL_DIFFICULTIES(TUNING_THROW_ERROR_MAJOR_THRESHOLD, 82);
    SET_ALL_DIFFICULTIES(TUNING_THROW_ERROR_EXTREME_THRESHOLD, 94);
    SET_ALL_DIFFICULTIES(TUNING_THROW_ERROR_RANDOM_ADJUST, 50);
    SET_ALL_DIFFICULTIES(TUNING_TAGGING_BODY_RADIUS, 50);
    SET_ALL_DIFFICULTIES(TUNING_TAGGING_EXTREMITY_RADIUS, 50);
    SET_ALL_DIFFICULTIES(TUNING_TAGGING_BALL_RADIUS, 50);
    SET_ALL_DIFFICULTIES(TUNING_PICKOFF_ERROR_MAGNITUDE, 75);
    SET_ALL_DIFFICULTIES(TUNING_GROUND_BOUNCE_DAMPENING_RATE, 62);
    SET_ALL_DIFFICULTIES(TUNING_WALL_BOUNCE_DAMPENING_RATE, 93);
    SET_ALL_DIFFICULTIES(TUNING_ROOKIE_CPU_PITCHER_EFF_MAX, 50);
    SET_ALL_DIFFICULTIES(TUNING_BASERUNNING_SPEED_TO_FIRST, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_HITNRUN_RATE, 75);
    SET_ALL_DIFFICULTIES(TUNING_CPU_BUNTSINGLE_RATE, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_FLYBALL_AGRESSIVENESS, 70);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_ADVANCE_ALL_DISTANCE, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_FLYBALL_DIVING_RANGE, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_FLYBALL_KNOWEARLYRATIO, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_PICKOFF_OUT_TIME_BUFFER, 50);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_PICKOFF_SAFE_TIME_BUFFER, 50);
    SET_ALL_DIFFICULTIES(TUNING_STRAFE_VS_SPRINT_SPEED, 80);
    SET_ALL_DIFFICULTIES(TUNING_CPU_PITCHER_IMPERFECT_RANGE, 50);
    SET_ALL_DIFFICULTIES(TUNING_CPU_FIELDER_RUNDOWN_BOOST, 75);
    SET_ALL_DIFFICULTIES(TUNING_CPU_RUNNER_STEAL_DELAY_MIN, 0);
    SET_ALL_DIFFICULTIES(TUNING_CPU_RUNNER_STEAL_DELAY_MAX, 30);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_STEAL_DELAY_MIN, 0);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_STEAL_DELAY_MAX, 30);
    SET_ALL_DIFFICULTIES(TUNING_RUNNER_STEAL_PITCHER_EQ, 80);
}

// Sets whether a controller shakes.
void cGameSettings::SetRumble(int controller, int rumble)
{
    mRumble[controller] = rumble;
}

// Whether a controller shakes.
int cGameSettings::GetRumble(int controller) const
{
    return mRumble[controller];
}

// Keeps a volume from 0 to 1 as a byte, rounded up.
void cGameSettings::SetVolume(int group, float volume)
{
    float level = ceil(volume * 255.0f);
    mVolumes.mVolumes[group] = (int)CLAMP(level, 0.0f, 255.0f);
}

// What the scenes play in a mode: a whole ball game, for one that is not known.
int cGameSettings::GetSceneType(int mode) const
{
    if (mode >= 0 && mode < NUM_GAMEMODES)
        return gGameModeScenes[mode];
    return kSceneTypeBaseball;
}

// Changes the mode, with what the scenes play and the name to show.
void cGameSettings::SetGameMode(int mode)
{
    mGameMode = mode;
    mSceneType = GetSceneType(mode);
    unsigned short name[MAX_MODE_NAME + 1];
    USTR_frombytes(name, (const unsigned char*)gGameModeNames[mode]);
    SetModeName(name);
}

// Keeps the name of the mode, cut short if it is too long.
void cGameSettings::SetModeName(const unsigned short* name)
{
    int length = USTR_strlen(name) + 1;
    if (length > MAX_MODE_NAME)
        length = MAX_MODE_NAME;
    USTR_strncpy(mModeName, name, length);
    mModeName[length - 1] = 0;
}

// Gives a side a controller. During a game its player is named after the controller.
void cGameSettings::SetController(int side, int controller)
{
    const int userTexts[NUM_CONTROLLERS] = { 0x261B, 0x261C, 0x3959, 0x395A };
    mControllerSlots[side] = controller;
    if (controller != -1 && gLocale->IsGameText())
        SetUserName(controller, gLocale->GetText(userTexts[controller]));
}

// Keeps the name of the user of a controller, cut short if it is too long.
void cGameSettings::SetUserName(int controller, const unsigned short* name)
{
    int length = USTR_strlen(name) + 1;
    if (length > MAX_USER_NAME)
        length = MAX_USER_NAME;
    USTR_strncpy(mUserNames[controller], name, length);
    mUserNames[controller][length - 1] = 0;
}

// Reads the settings from a saved game, or writes them to it.
void cGameSettings::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mMode, sizeof(mMode));
    transfer.TransferBytes(cursor, &mUnk10, sizeof(mUnk10));
    transfer.TransferBytes(cursor, &mDifficulty, sizeof(mDifficulty));
    transfer.TransferBytes(cursor, &mInningLimit, sizeof(mInningLimit));
    transfer.TransferBytes(cursor, &mInjuries, sizeof(mInjuries));
    transfer.TransferBytes(cursor, &mSuspensions, sizeof(mSuspensions));
    transfer.TransferBytes(cursor, &mFieldingErrors, sizeof(mFieldingErrors));
    transfer.TransferBytes(cursor, &mDesignatedHitterRule, sizeof(mDesignatedHitterRule));
    transfer.TransferBytes(cursor, &mStrikeZoneShown, sizeof(mStrikeZoneShown));
    transfer.TransferBytes(cursor, &mZoneCellsSetting, sizeof(mZoneCellsSetting));
    transfer.TransferBytes(cursor, &mLandingSpotShown, sizeof(mLandingSpotShown));
    transfer.TransferBytes(cursor, &mUnk3C, sizeof(mUnk3C));
    transfer.TransferBytes(cursor, &mUnk40, sizeof(mUnk40));
    transfer.TransferBytes(cursor, &mBatterCard, sizeof(mBatterCard));
    transfer.TransferBytes(cursor, &mUnk48, sizeof(mUnk48));
    transfer.TransferBytes(cursor, &mUnk4C, sizeof(mUnk4C));
    transfer.TransferBytes(cursor, &mPitchCursorSetting, sizeof(mPitchCursorSetting));
    transfer.TransferBytes(cursor, &mUnk54, sizeof(mUnk54));
    transfer.TransferBytes(cursor, &mRumble, sizeof(mRumble));
    transfer.TransferBytes(cursor, &mUnk68, sizeof(mUnk68));
    transfer.TransferBytes(cursor, &mControllerSlots, sizeof(mControllerSlots));
    transfer.TransferBytes(cursor, &mSceneType, sizeof(mSceneType));
    transfer.TransferBytes(cursor, &mUniforms, sizeof(mUniforms));
    transfer.TransferBytes(cursor, &mSongBannerPosition, sizeof(mSongBannerPosition));
    transfer.TransferBytes(cursor, &mUnk114, sizeof(mUnk114));
    transfer.TransferBytes(cursor, &mUnk118, sizeof(mUnk118));
    transfer.TransferBytes(cursor, &mUnk11C, sizeof(mUnk11C));
    transfer.TransferBytes(cursor, &mIsDemo, sizeof(mIsDemo));
    transfer.TransferBytes(cursor, &mBattingView, sizeof(mBattingView));
    transfer.TransferBytes(cursor, &mFieldingView, sizeof(mFieldingView));
    transfer.TransferBytes(cursor, &mHitLineShown, sizeof(mHitLineShown));
    transfer.TransferBytes(cursor, &mThrowMeterShown, sizeof(mThrowMeterShown));
    transfer.TransferBytes(cursor, &mPlayerNamesShown, sizeof(mPlayerNamesShown));
    transfer.TransferBytes(cursor, &mPlayerIconsShown, sizeof(mPlayerIconsShown));
    transfer.TransferBytes(cursor, &mReplaySetting, sizeof(mReplaySetting));
    transfer.TransferBytes(cursor, &mCheckedSwingErrors, sizeof(mCheckedSwingErrors));
    transfer.TransferBytes(cursor, &mNoMissedSwingReplay, sizeof(mNoMissedSwingReplay));
    transfer.TransferBytes(cursor, &mUnk14C, sizeof(mUnk14C));
    transfer.TransferBytes(cursor, &mUnk148, sizeof(mUnk148));
    for (int i = 0; i < 2; ++i) {
        transfer.TransferBytes(cursor, &mShowdownGoal[i], sizeof(mShowdownGoal[i]));
        transfer.TransferBytes(cursor, &mUnk15C[i], sizeof(mUnk15C[i]));
        transfer.TransferBytes(cursor, &mUnk164[i], sizeof(mUnk164[i]));
        transfer.TransferBytes(cursor, &mUnk16C[i], sizeof(mUnk16C[i]));
        transfer.TransferBytes(cursor, &mUnk174[i], sizeof(mUnk174[i]));
        transfer.TransferBytes(cursor, &mUnk17C[i], sizeof(mUnk17C[i]));
    }
    transfer.TransferBytes(cursor, &mUnk18C, sizeof(mUnk18C));
    transfer.TransferBytes(cursor, &mUnk190, sizeof(mUnk190));
    transfer.TransferBytes(cursor, &mShowPitchTrail, sizeof(mShowPitchTrail));
    transfer.TransferBytes(cursor, &mTradeDeadline, sizeof(mTradeDeadline));
    transfer.TransferBytes(cursor, &mCpuInitiatedTrades, sizeof(mCpuInitiatedTrades));
    transfer.TransferBytes(cursor, &mFairTrades, sizeof(mFairTrades));
    transfer.TransferBytes(cursor, &mUsesBudget, sizeof(mUsesBudget));
    transfer.TransferBytes(cursor, &mBudgetDifficulty, sizeof(mBudgetDifficulty));
    transfer.TransferBytes(cursor, &mHasOwnerNews, sizeof(mHasOwnerNews));
    transfer.TransferBytes(cursor, &mUnk1EC, sizeof(mUnk1EC));
    transfer.TransferBytes(cursor, &mPlayersTire, sizeof(mPlayersTire));
    transfer.TransferBytes(cursor, &mUseRatingBoost, sizeof(mUseRatingBoost));
    transfer.TransferBytes(cursor, &mUnk1F8, sizeof(mUnk1F8));
    transfer.TransferBytes(cursor, &mFanInterest, sizeof(mFanInterest));
    transfer.TransferBytes(cursor, &mHasUserWon, sizeof(mHasUserWon));
    transfer.TransferBytes(cursor, &mModeName, sizeof(mModeName));
    transfer.TransferBytes(cursor, &mGameMode, sizeof(mGameMode));
    transfer.TransferBytes(cursor, &mTuningDifficulty, sizeof(mTuningDifficulty));
    transfer.TransferBytes(cursor, &mTuning, sizeof(mTuning));
    transfer.TransferBytes(cursor, &mUnk188, sizeof(mUnk188));
    transfer.TransferBytes(cursor, &mOldFilmShown, sizeof(mOldFilmShown));
    transfer.TransferBytes(cursor, &mUnk230, sizeof(mUnk230));
}

// Reads or writes the settings that stay the same from game to game.
void cGameSettings::TransferPlayerSettings(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mUnk000, sizeof(mUnk000));
    transfer.TransferBytes(cursor, &mVolumes, sizeof(mVolumes));
    transfer.TransferBytes(cursor, &mSongs, sizeof(mSongs));
}

// Picks the difficulty whose tuning is being edited.
void cGameSettings::SetTuningDifficulty(int difficulty)
{
    mTuningDifficulty = difficulty;
}

// Changes a tuning setting for the difficulty being edited, or for the one a side plays at.
void cGameSettings::SetTuning(int tuning, int value, int side, int edited)
{
    int difficulty;
    if (edited == 0)
        difficulty = mDifficulty[side];
    else
        difficulty = mTuningDifficulty;
    mTuning[difficulty][tuning] = value;
}

// Reads a tuning setting for the same choice of difficulties.
int cGameSettings::GetTuning(int tuning, int side, int edited) const
{
    int difficulty;
    if (edited == 0)
        difficulty = mDifficulty[side];
    else
        difficulty = mTuningDifficulty;
    return mTuning[difficulty][tuning];
}

// Reads a side's tuning setting as a share, from 0 to 1.
float cGameSettings::GetTuningShare(int tuning, int side) const
{
    return GetTuning(tuning, side, 0) * 0.01f;
}

// Does nothing. The tuning screen of the menus calls it when it closes.
void cGameSettings::OnTuningClosed()
{
}
