// fetransitionactions.cpp: the actions a front end transition performs. Each action reads its
// choice from the transition's record and applies it to the game when the front end changes state.
#include "common/main/tp.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/frontend/festate.h"
#include "common/frontend/fetransitionactions.h"

#include "common/ai/general/basedirections.h"
#include "common/testhash.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/festatemachine.h"
#include "common/audio/audio.h"

#include <string.h>

static const char* sActionEnabled = "1";
static const char* sActionSeparator = ",";

// Reads the "1," or "0," in front of an action's text.
bool cFEAction::ParseEnabled(const char*& text, int size)
{
    unsigned int copied = 0;
    if (strlen(text) != 0) {
        char enabled[4];
        CopyTextToSeparator(text, size, enabled, sizeof(enabled), sActionSeparator, 1, &copied);
        if (copied + 1 < size)
            text += copied + 1;
        else
            text += copied;
        if (strcmp(sActionEnabled, enabled) == 0)
            return true;
    }
    return false;
}

#define FE_GAME_MODES(CHOICE)                             \
    CHOICE(PLAYNOW, GAMEMODE_PLAYNOW)                     \
    CHOICE(EXHIBITION, GAMEMODE_EXHIBITION)               \
    CHOICE(SEASON, GAMEMODE_SEASON)                       \
    CHOICE(BATTINGPRACTICE, GAMEMODE_BATTINGPRACTICE)     \
    CHOICE(BATTINGMINIGAME2, GAMEMODE_BATTINGMINIGAME2)   \
    CHOICE(PITCHINGMINIGAME, GAMEMODE_PITCHINGMINIGAME)   \
    CHOICE(FIELDINGMINIGAME1, GAMEMODE_FIELDINGMINIGAME1) \
    CHOICE(HRDERBY, GAMEMODE_HRDERBY)                     \
    CHOICE(PITCHERSHOWDOWN, GAMEMODE_PITCHERSHOWDOWN)     \
    CHOICE(BATTERPITCHERDUEL, GAMEMODE_BATTERPITCHERDUEL) \
    CHOICE(MANAGERMODE, GAMEMODE_MANAGERMODE)             \
    CHOICE(SCENARIOMODE, GAMEMODE_SCENARIOMODE)           \
    CHOICE(DYNASTYMODE, GAMEMODE_DYNASTYMODE)             \
    CHOICE(OWNERMODE, GAMEMODE_OWNERMODE)                 \
    CHOICE(NETWORKGAME, GAMEMODE_NETWORKGAME)             \
    CHOICE(PREVIEW_STADIUM, GAMEMODE_PREVIEW_STADIUM)     \
    CHOICE(TOURNAMENT_1, GAMEMODE_TOURNAMENT_1)           \
    CHOICE(TOURNAMENT_2, GAMEMODE_TOURNAMENT_2)           \
    CHOICE(TOURNAMENT_3, GAMEMODE_TOURNAMENT_3)           \
    CHOICE(TOURNAMENT_4, GAMEMODE_TOURNAMENT_4)           \
    CHOICE(TOURNAMENT_5, GAMEMODE_TOURNAMENT_5)           \
    CHOICE(TOURNAMENT_6, GAMEMODE_TOURNAMENT_6)           \
    CHOICE(TOURNAMENT_7, GAMEMODE_TOURNAMENT_7)           \
    CHOICE(TOURNAMENT_8, GAMEMODE_TOURNAMENT_8)

static const char* sGameModeChoices = "0#Game# " FE_GAME_MODES(FE_CHOICE_TEXT);
static const char* sGameModeNames[] = { FE_GAME_MODES(FE_CHOICE_NAME) };
static const int sGameModes[] = { FE_GAME_MODES(FE_CHOICE_VALUE) };

// -999 is the value of a record that names no mode.
bool cFESetGameMode::IsSet() const
{
    if (mMode == -999)
        return false;
    return true;
}

// Gives the mode to the database and to both sets of game settings, and clears the menus'
// choices.
void cFESetGameMode::Perform(const cFEExit&)
{
    if (IsSet()) {
        int mode = mMode;
        lbl_8061930C->SetGameMode(mode);
        lbl_806192E0->mGames[0]->mSettings->SetGameMode(mode);
        lbl_806192E0->mGames[1]->mSettings->SetGameMode(mode);
        cFESettings::Get()->mData.SetToDefaults();
    }
}

// The switch, then the name of a mode from the list above.
void cFESetGameMode::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* choice = text;
        int mode = 0;
        if (ParseEnabled(choice, size)) {
            for (; mode < FE_NUM_ELEMENTS(sGameModeNames); ++mode) {
                if (strcmp(choice, sGameModeNames[mode]) == 0) {
                    mMode = sGameModes[mode];
                    break;
                }
            }
        } else {
            mMode = -999;
        }
    }
}

// Shown in EA's editor as a check box with the list of modes.
void cFESetGameMode::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "SetGameMode", this, sGameModeChoices);
}

// Only the front end is told; the database keeps its mode.
void cFESetSubGameMode::Perform(const cFEExit&)
{
    if (IsSet()) {
        int mode = mMode;
        cFEManager::Get()->SetSubGameMode(mode);
    }
}

// The same list of modes under a name of its own.
void cFESetSubGameMode::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "SetSubGameMode", this, sGameModeChoices);
}

// Counts as set once the state for a played game is named.
bool cFESetReturnStates::IsSet() const
{
    if (mPlayed == 0)
        return false;
    return true;
}

// Hands the three states to the state machine, which goes to one of them after the game.
void cFESetReturnStates::Perform(const cFEExit&)
{
    if (IsSet())
        cFEStateMachine::Get()->SetReturnStates(mPlayed, mQuit, mPoints);
}

// The three state names follow the switch: played, quit, points.
void cFESetReturnStates::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* names = text;
        unsigned int copied = 0;
        if (ParseEnabled(names, size)) {
            char played[40];
            char quit[40];
            CopyTextToSeparator(names, size, played, sizeof(played), sActionSeparator, 1, &copied);
            if (copied + 1 < size) {
                names += copied + 1;
                CopyTextToSeparator(names, size - (copied + 1), quit, sizeof(quit),
                                    sActionSeparator, 1, &copied);
                if (copied + 1 < size)
                    names += copied + 1;
                else
                    names += copied;
            } else {
                names += copied;
            }
            mPlayed = HashString(played, 0);
            mQuit = HashString(quit, 0);
            mPoints = HashString(names, 0);
        } else {
            mQuit = 0;
            mPlayed = 0;
            mPoints = 0;
        }
    }
}

// A check box with three text fields.
void cFESetReturnStates::Register(cTunables* record)
{
    record->AddParsable("checkboxenablededit", "SetReturnStates", this, "0,Played,Quit,Points");
}

#define FE_SOUNDS(CHOICE) \
    CHOICE(NONE, -1)      \
    CHOICE(FE_GO_BACK, 160)

static const char* sSoundChoices = "0#Name#" FE_SOUNDS(FE_CHOICE_TEXT);
static const char* sSoundNames[] = { FE_SOUNDS(FE_CHOICE_NAME) };
static const int sSounds[] = { FE_SOUNDS(FE_CHOICE_VALUE) };

// 157 stands for no change of sound.
bool cFEChangeSoundFX::IsSet() const
{
    if (mSound == 157)
        return false;
    return true;
}

// Plays the sound unless the screen was left quietly.
void cFEChangeSoundFX::Perform(const cFEExit& exit)
{
    if (exit.mQuiet == 0)
        FrontendAudio::Get()->Play(mSound);
}

// The switch, then the name of a sound.
void cFEChangeSoundFX::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* choice = text;
        int sound = 0;
        if (ParseEnabled(choice, size)) {
            for (; sound < FE_NUM_ELEMENTS(sSoundNames); ++sound) {
                if (strcmp(choice, sSoundNames[sound]) == 0) {
                    mSound = sSounds[sound];
                    break;
                }
            }
        } else {
            mSound = 157;
        }
    }
}

// A check box with the list of sounds.
void cFEChangeSoundFX::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "ChangeSoundFX", this, sSoundChoices);
}

#define FE_MOVIES(CHOICE)       \
    CHOICE(CURRENT, -3)         \
    CHOICE(LAST_MOVIE, -2)      \
    CHOICE(NONE, -1)            \
    CHOICE(MAINMENU, 0)         \
    CHOICE(GENERIC, 1)          \
    CHOICE(SEASON, 2)           \
    CHOICE(PLAYNOW, 3)          \
    CHOICE(FRANCHISE, 4)        \
    CHOICE(TOURNAMENT, 5)       \
    CHOICE(HRDERBY, 6)          \
    CHOICE(NETWORK, 7)          \
    CHOICE(CREDIT_MAIN, 8)      \
    CHOICE(EASPORTS, 9)         \
    CHOICE(THX, 10)             \
    CHOICE(MVPINTRO, 11)        \
    CHOICE(DEMO, 12)            \
    CHOICE(CROSSSELL, 13)       \
    CHOICE(TUT_RUN_BASIC, 14)   \
    CHOICE(TUT_FIELD_BASIC, 15) \
    CHOICE(TUT_BAT_BASIC, 16)   \
    CHOICE(TUT_PITCH_BASIC, 17) \
    CHOICE(TUT_BAT_PITCH, 18)   \
    CHOICE(FRAN_GENERIC, 57)    \
    CHOICE(FRAN_CELEBRATE, 58)

static const char* sMovieChoices = "0#Movie# " FE_MOVIES(FE_CHOICE_TEXT) "#Loop#TRUE,FALSE";
static const char* sMovieNames[] = { FE_MOVIES(FE_CHOICE_NAME) };
static const int sMovies[] = { FE_MOVIES(FE_CHOICE_VALUE) };

// -3 leaves the movie that is playing alone.
bool cFEChangeMovie::IsSet() const
{
    if (mMovie == -3)
        return false;
    return true;
}

// Changes the movie behind the menus; mLoop is not passed on.
void cFEChangeMovie::Perform(const cFEExit&)
{
    if (IsSet())
        cFEMoviePlayer::Get()->Play(mMovie, 0);
}

// The movie's name, then whether it loops.
void cFEChangeMovie::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* choice = text;
        unsigned int copied = 0;
        int movie = 0;
        if (ParseEnabled(choice, size)) {
            char name[20];
            CopyTextToSeparator(choice, size, name, sizeof(name), sActionSeparator, 1, &copied);
            for (; movie < FE_NUM_ELEMENTS(sMovieNames); ++movie) {
                if (strcmp(name, sMovieNames[movie]) == 0) {
                    mMovie = sMovies[movie];
                    break;
                }
            }
            if (strcmp(choice, "FALSE") == 0)
                mLoop = 0;
        } else {
            mMovie = -3;
            mLoop = 1;
        }
    }
}

// A check box with the list of movies and the loop choice.
void cFEChangeMovie::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "ChangeMovie", this, sMovieChoices);
}

#define FE_ACTIONS(CHOICE)      \
    CHOICE(ADVANCE_DAY, 1 << 0) \
    CHOICE(LOAD_DEFAULT_DB, 1 << 1)

static const char* sActionChoices = FE_ACTIONS(FE_CHOICE_TEXT);
static const char* sActionNames[] = { FE_ACTIONS(FE_CHOICE_NAME) };
static const int sActions[] = { FE_ACTIONS(FE_CHOICE_VALUE) };

// Set when at least one action is ticked.
bool cFEActionList::IsSet() const
{
    if (mActions == 0)
        return false;
    return true;
}

// Only the default database is loaded here; ADVANCE_DAY does nothing.
void cFEActionList::Perform(const cFEExit&)
{
    if (IsSet()) {
        if (mActions & (1 << 1)) {
            lbl_8061930C->ClearLinkAndCompactRows();
            lbl_8061930C->LoadRosters();
            lbl_8061930C->LoadSchedule(kTeamLevelMajor);
        }
    }
}

// Any number of action names, separated by commas. Empty text clears them.
void cFEActionList::Parse(const char* text, int size)
{
    unsigned int copied = 0;
    if (strlen(text) != 0) {
        do {
            char name[20];
            CopyTextToSeparator(text, size, name, sizeof(name), sActionSeparator, 1, &copied);
            size -= copied + 1;
            if (size > 0)
                text += copied + 1;
            else
                text += copied;
            for (int action = 0; action < FE_NUM_ELEMENTS(sActionNames); ++action) {
                if (strcmp(name, sActionNames[action]) == 0) {
                    mActions |= sActions[action];
                    break;
                }
            }
        } while (size > 0);
    } else {
        mActions = 0;
    }
}

// A list of check boxes.
void cFEActionList::Register(cTunables* record)
{
    record->AddParsable("checkboxlist", "ActionList", this, sActionChoices);
}

static const char* sStampFlagChoices = FE_STAMP_FLAGS(FE_CHOICE_TEXT);
static const char* sStampFlagNames[] = { FE_STAMP_FLAGS(FE_CHOICE_NAME) };
static const int sStampFlags[] = { FE_STAMP_FLAGS(FE_CHOICE_VALUE) };

// Set when at least one flag is ticked.
bool cFEStampFlags::IsSet() const
{
    if (mFlags == 0)
        return false;
    return true;
}

// Replaces the flags the last transition left, also when none is ticked.
void cFEStampFlags::Perform(const cFEExit&)
{
    cFESettings::Get()->mStampFlags = mFlags;
}

// Any number of flag names, separated by commas. Empty text clears them.
void cFEStampFlags::Parse(const char* text, int size)
{
    unsigned int copied = 0;
    if (strlen(text) != 0) {
        do {
            char name[40];
            CopyTextToSeparator(text, size, name, sizeof(name), sActionSeparator, 1, &copied);
            size -= copied + 1;
            if (size > 0)
                text += copied + 1;
            else
                text += copied;
            for (int flag = 0; flag < FE_NUM_ELEMENTS(sStampFlagNames); ++flag) {
                if (strcmp(name, sStampFlagNames[flag]) == 0) {
                    mFlags |= sStampFlags[flag];
                    break;
                }
            }
        } while (size > 0);
    } else {
        mFlags = 0;
    }
}

// A list of check boxes.
void cFEStampFlags::Register(cTunables* record)
{
    record->AddParsable("checkboxlist", "StampFlags", this, sStampFlagChoices);
}

static const char* sStampChoices = "0#Stamp#" FE_STAMPS(FE_CHOICE_TEXT);
// A stamp is its place in this list; the first is no stamp.
static const char* sStampNames[FE_NUM_STAMPS] = { "", FE_STAMPS(FE_CHOICE_NAME) };

// 0 is no stamp.
bool cFESetStamp::IsSet() const
{
    if (mStamp == 0)
        return false;
    return true;
}

// Replaces the stamp the last transition left, also when none is named.
void cFESetStamp::Perform(const cFEExit&)
{
    cFESettings::Get()->mStamp = mStamp;
}

// The switch, then the name of a stamp.
void cFESetStamp::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* choice = text;
        int stamp = 0;
        if (ParseEnabled(choice, size)) {
            for (; stamp < FE_NUM_ELEMENTS(sStampNames); ++stamp) {
                if (strcmp(choice, sStampNames[stamp]) == 0) {
                    mStamp = stamp;
                    break;
                }
            }
        } else {
            mStamp = 0;
        }
    }
}

// A check box with the list of stamps.
void cFESetStamp::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "SetStamp", this, sStampChoices);
}
