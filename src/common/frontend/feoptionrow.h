// feoptionrow.h: the rows of the options menus (screens/fesmartoptions.h): a line of text, two
// arrows and what is picked. Each row changes one option of the game. The path and the names are
// ours (evidence.tsv).
#ifndef FEOPTIONROW_H
#define FEOPTIONROW_H

#include "common/ai/player/player.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feelement.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"

class cFEGridGroup;
class cFESpinGroup;

// What the rows of the options menus change. Most of it is kept in the game's settings, the rest in
// the front end's own. The lines of text are not known, so an option is named only where the code
// tells what it does.
enum eFEOption {
    OPTION_INNINGS = 0x00,
    OPTION_MODE = 0x01,
    OPTION_02 = 0x02,
    OPTION_03 = 0x03,
    OPTION_04 = 0x04,
    OPTION_05 = 0x05,
    OPTION_06 = 0x06,
    OPTION_07 = 0x07,
    OPTION_08 = 0x08,
    OPTION_09 = 0x09,
    OPTION_0A = 0x0A,
    OPTION_0B = 0x0B,
    OPTION_0C = 0x0C,
    OPTION_0D = 0x0D,
    OPTION_0E = 0x0E,
    OPTION_0F = 0x0F,
    OPTION_INJURIES = 0x10,
    OPTION_SUSPENSIONS = 0x11,
    OPTION_FIELDING_ERRORS = 0x12,
    OPTION_13 = 0x13,
    OPTION_14 = 0x14,
    OPTION_15 = 0x15,
    OPTION_16 = 0x16,
    OPTION_17 = 0x17,
    OPTION_18 = 0x18,
    OPTION_19 = 0x19,
    OPTION_1A = 0x1A,
    OPTION_1B = 0x1B,
    OPTION_1C = 0x1C,
    OPTION_1D = 0x1D,
    OPTION_1E = 0x1E,
    OPTION_1F = 0x1F,
    OPTION_RATING_BOOST = 0x20,
    OPTION_21 = 0x21,
    OPTION_22 = 0x22,
    OPTION_23 = 0x23,
    OPTION_24 = 0x24,
    OPTION_25 = 0x25,
    OPTION_26 = 0x26,
    OPTION_27 = 0x27,
    OPTION_28 = 0x28,
    OPTION_29 = 0x29,
    NUM_CACHED_OPTIONS,

    OPTION_DIFFICULTY = 0x2A,
    OPTION_RUMBLE_1 = 0x2B,
    OPTION_RUMBLE_2 = 0x2C,
    OPTION_RUMBLE_3 = 0x2D,
    OPTION_RUMBLE_4 = 0x2E,

    // One choice that both sides play with.
    OPTION_2F = 0x2F,
    OPTION_30 = 0x30,
    OPTION_31 = 0x31,
    OPTION_32 = 0x32,
    OPTION_33 = 0x33,
    OPTION_34 = 0x34,

    // The volumes, each of one group of sounds.
    OPTION_VOLUME_0 = 0x35,
    OPTION_VOLUME_3 = 0x36,
    OPTION_VOLUME_1 = 0x37,
    OPTION_VOLUME_4 = 0x38,
    OPTION_VOLUME_2 = 0x39,

    // The situation a scenario starts from.
    OPTION_SCENARIO_INNING = 0x3A,
    OPTION_SCENARIO_HALF = 0x3B,
    OPTION_SCENARIO_OUTS = 0x3C,
    OPTION_SCENARIO_STRIKES = 0x3D,
    OPTION_SCENARIO_BALLS = 0x3E,
    OPTION_SCENARIO_RUNS_1 = 0x3F,
    OPTION_SCENARIO_RUNS_2 = 0x40,
    OPTION_SCENARIO_PITCHER_1 = 0x41,
    OPTION_SCENARIO_PITCHER_2 = 0x42,
    OPTION_SCENARIO_STAMINA_1 = 0x43,
    OPTION_SCENARIO_STAMINA_2 = 0x44,
    OPTION_SCENARIO_BATTER = 0x45,
    OPTION_SCENARIO_OTHER_BATTER = 0x46,
    OPTION_SCENARIO_RUNNER_1 = 0x47,
    OPTION_SCENARIO_RUNNER_2 = 0x48,
    OPTION_SCENARIO_RUNNER_3 = 0x49,

    // The pitcher of a practice.
    OPTION_PITCHER_DELIVERY = 0x4A,
    OPTION_PITCHER_THROWS = 0x4B,

    // Kept in the front end's settings.
    OPTION_SEASON_LENGTH = 0x4C,
    OPTION_4D = 0x4D,
    OPTION_4E = 0x4E,
    OPTION_4F = 0x4F,
    OPTION_50 = 0x50,
    OPTION_51 = 0x51,
    OPTION_USER_PROFILE = 0x52,
    OPTION_53 = 0x53,

    // The numbers that tune the game. Only the first 46 have a row.
    OPTION_TUNING_0 = 0x54,
    OPTION_TUNING_1 = 0x55,
    OPTION_TUNING_2 = 0x56,
    OPTION_TUNING_3 = 0x57,
    OPTION_TUNING_4 = 0x58,
    OPTION_TUNING_5 = 0x59,
    OPTION_TUNING_6 = 0x5A,
    OPTION_TUNING_7 = 0x5B,
    OPTION_TUNING_8 = 0x5C,
    OPTION_TUNING_9 = 0x5D,
    OPTION_TUNING_10 = 0x5E,
    OPTION_TUNING_11 = 0x5F,
    OPTION_TUNING_12 = 0x60,
    OPTION_TUNING_13 = 0x61,
    OPTION_TUNING_14 = 0x62,
    OPTION_TUNING_15 = 0x63,
    OPTION_TUNING_16 = 0x64,
    OPTION_TUNING_17 = 0x65,
    OPTION_TUNING_18 = 0x66,
    OPTION_TUNING_19 = 0x67,
    OPTION_TUNING_20 = 0x68,
    OPTION_TUNING_21 = 0x69,
    OPTION_TUNING_22 = 0x6A,
    OPTION_TUNING_23 = 0x6B,
    OPTION_TUNING_24 = 0x6C,
    OPTION_TUNING_25 = 0x6D,
    OPTION_TUNING_26 = 0x6E,
    OPTION_TUNING_27 = 0x6F,
    OPTION_TUNING_28 = 0x70,
    OPTION_TUNING_29 = 0x71,
    OPTION_TUNING_30 = 0x72,
    OPTION_TUNING_31 = 0x73,
    OPTION_TUNING_32 = 0x74,
    OPTION_TUNING_33 = 0x75,
    OPTION_TUNING_34 = 0x76,
    OPTION_TUNING_35 = 0x77,
    OPTION_TUNING_36 = 0x78,
    OPTION_TUNING_37 = 0x79,
    OPTION_TUNING_38 = 0x7A,
    OPTION_TUNING_39 = 0x7B,
    OPTION_TUNING_40 = 0x7C,
    OPTION_TUNING_41 = 0x7D,
    OPTION_TUNING_42 = 0x7E,
    OPTION_TUNING_43 = 0x7F,
    OPTION_TUNING_44 = 0x80,
    OPTION_TUNING_45 = 0x81,
    OPTION_LAST_TUNING = 0xAC
};

// What a game's settings say for an option, and changing it.
int GetOption(eFEOption option, const cGameSettings* settings);
void SetOption(eFEOption option, cGameSettings* settings, int value);
// The same for the volumes, from 0 to 1. A volume is heard at once.
float GetVolumeOption(eFEOption option, const cGameSettings* settings);
void SetVolumeOption(eFEOption option, cGameSettings* settings, float volume);

// One row of an options menu, and the option it changes.
class cFEOptionRow {
public:
    cFEOptionRow(eFEOption option, int labelId, int count)
        : mRow(-1), mOption(option), mLabelId(labelId), mCount(count) {}
    virtual ~cFEOptionRow() {}

    // What is picked: its place in the row, and the value it stands for.
    virtual int GetIndex() = 0;
    virtual void SetIndex(int index) = 0;
    virtual int GetValue() = 0;
    virtual void SelectValue(int value) = 0;

    // Takes the value from the settings, and puts it there.
    virtual void Load() = 0;
    virtual void Store() = 0;
    // Writes the line of text and what can be picked.
    virtual void Refresh() = 0;

    // Something else was picked.
    virtual void OnChanged() {}
    // An arrow of the row was pressed: 1 for the next one, 0 for the one before.
    virtual void OnSpin(int direction) {}

    // What the row is on the screen.
    cFEGroup* GetGroup();
    cFETextButton* GetLabel();
    cFETextList* GetTextList();
    cFESpinGroup* GetSpinGroup();

    // How many there are to pick from. A row with only one is grayed out.
    void SetCount(int count);

    // The table that the open options menu shows its rows in, and the settings they change.
    static cFEGridGroup* sGrid;
    static cGameSettings* sSettings;

    int mRow; // Its place in the menu, or -1.
    eFEOption mOption;
    int mLabelId;
    int mCount;
};

// A row that picks one of a list of texts, each with a value.
class cFEListRow : public cFEOptionRow {
public:
    cFEListRow(eFEOption option, int labelId, int count) : cFEOptionRow(option, labelId, count) {}
    virtual ~cFEListRow() {}

    virtual int GetIndex();
    virtual void SetIndex(int index);
    virtual int GetValue();
    virtual void SelectValue(int value);
    virtual void Refresh();

    virtual int GetTextIdAt(int index) = 0;
    virtual int GetValueAt(int index) = 0;
};

// A list for one of the game's settings.
class cFESettingRow : public cFEListRow {
public:
    cFESettingRow(eFEOption option, int labelId, int count) : cFEListRow(option, labelId, count) {}
    virtual ~cFESettingRow() {}

    virtual void Load();
    virtual void Store();
};

// One line of a list: the value and the text that stands for it.
struct cFEOptionChoice {
    int mValue;
    int mTextId;
};

// A list that is written down in a table.
class cFEListTableRow : public cFEListRow {
public:
    cFEListTableRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListRow(option, labelId, count), mChoices(choices) {}
    virtual ~cFEListTableRow() {}

    virtual int GetTextIdAt(int index) { return mChoices[index].mTextId; }
    virtual int GetValueAt(int index) { return mChoices[index].mValue; }

private:
    const cFEOptionChoice* mChoices;
};

// The same for one of the game's settings.
class cFESettingTableRow : public cFESettingRow {
public:
    cFESettingTableRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingRow(option, labelId, count), mChoices(choices) {}
    virtual ~cFESettingTableRow() {}

    virtual int GetTextIdAt(int index) { return mChoices[index].mTextId; }
    virtual int GetValueAt(int index) { return mChoices[index].mValue; }

private:
    const cFEOptionChoice* mChoices;
};

// OPTION_0A, which cannot be changed in one of the modes.
class cFEOption0ARow : public cFESettingTableRow {
public:
    cFEOption0ARow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count), mLocked(false) {}

    virtual void Load() {
        cFESettingTableRow::Load();
        SetLocked(mLocked);
    }

    // Shows the first choice and grays the row out, or lets it be changed again.
    void SetLocked(bool locked);

private:
    bool mLocked;
};

// How the home team's pitcher throws the ball. Always starts at the same one, the 15th of the list.
class cFEDeliveryRow : public cFEListTableRow {
public:
    cFEDeliveryRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListTableRow(option, labelId, choices, count) {}

    virtual void Store() {
        cInGameTeam* team = &gGameStore->mGames[0]->mGame.mState->mTeams[TEAM_HOME];
        int pitcher = team->mLineup.mPositions[POSITION_PITCHER];
        team->SetPitcherRating(PITCHATTRIB_PITCHER_DELIVERY, pitcher, GetTextList()->GetValue());
    }
    virtual void Load() { SetIndex(14); }
};

// The hand the home team's pitcher throws with.
class cFEThrowsRow : public cFEListTableRow {
public:
    cFEThrowsRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListTableRow(option, labelId, choices, count) {}

    virtual void Store() {
        cInGameTeam* team = &gGameStore->mGames[0]->mGame.mState->mTeams[TEAM_HOME];
        int pitcher = team->mLineup.mPositions[POSITION_PITCHER];
        team->SetPlayerRating(PLAYERATTRIB_THROWS, pitcher, GetTextList()->GetValue());
    }
    virtual void Load() {
        cInGameTeam* team = &gGameStore->mGames[0]->mGame.mState->mTeams[TEAM_HOME];
        int pitcher = team->mLineup.mPositions[POSITION_PITCHER];
        SelectValue(team->GetThrowingHand(pitcher));
    }
};

// OPTION_MODE. The last of the modes locks OPTION_0A.
class cFEModeRow : public cFESettingTableRow {
public:
    cFEModeRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count) {}
    virtual ~cFEModeRow() {}

    virtual void OnChanged();
};

// OPTION_03.
class cFEOption03Row : public cFESettingTableRow {
public:
    cFEOption03Row(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count) {}
    virtual ~cFEOption03Row() {}

    virtual void SelectValue(int value);
};

// The difficulty. Each brings the mode that goes with it.
class cFEDifficultyRow : public cFESettingTableRow {
public:
    cFEDifficultyRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count), mDifficulty(-1) {}
    virtual ~cFEDifficultyRow() {}

    virtual void OnChanged();

private:
    int mDifficulty;
};

// A volume, from 0 to 5.
class cFEVolumeRow : public cFESettingTableRow {
public:
    cFEVolumeRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count) {}
    virtual ~cFEVolumeRow() {}

    virtual void Load();
    virtual void Store();
};

// How many games a season has.
class cFESeasonLengthRow : public cFESettingTableRow {
public:
    cFESeasonLengthRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count) {}
    virtual ~cFESeasonLengthRow() {}

    virtual void Load();
    virtual void Store();
};

// Which of the stored user profiles is used, or none. The texts are the names of the profiles.
class cFEUserProfileRow : public cFEOptionRow {
public:
    cFEUserProfileRow(eFEOption option);
    virtual ~cFEUserProfileRow() {}

    virtual int GetIndex() { return GetTextList()->GetIndex(); }
    virtual void SetIndex(int index) { GetTextList()->SetIndex(index); }
    virtual int GetValue() { return GetTextList()->GetValue(); }
    virtual void SelectValue(int value) { GetTextList()->SelectValue(value); }
    virtual void Load();
    virtual void Store();
    virtual void Refresh();
    virtual void OnSpin(int direction);

private:
    void ShowName();
};

// OPTION_4E. With the first choice OPTION_50 cannot be changed.
class cFEOption4ERow : public cFEListTableRow {
public:
    cFEOption4ERow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListTableRow(option, labelId, choices, count) {}
    virtual ~cFEOption4ERow() {}

    virtual void Load();
    virtual void Store();
    virtual void Refresh();
    virtual void OnChanged();
};

// OPTION_4F. With the first choice OPTION_51 cannot be changed.
class cFEOption4FRow : public cFEListTableRow {
public:
    cFEOption4FRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListTableRow(option, labelId, choices, count) {}
    virtual ~cFEOption4FRow() {}

    virtual void Load();
    virtual void Store();
    virtual void Refresh();
    virtual void OnChanged();
};

// OPTION_50 and OPTION_51: the same choice for the first and for the second of two.
class cFEOption50Row : public cFEListTableRow {
public:
    cFEOption50Row(bool second, eFEOption option, int labelId, const cFEOptionChoice* choices,
                   int count)
        : cFEListTableRow(option, labelId, choices, count), mSecond(second) {}
    virtual ~cFEOption50Row() {}

    virtual void Load();
    virtual void Store();

private:
    bool mSecond;
};

// OPTION_4D, on or off.
class cFEOption4DRow : public cFEListTableRow {
public:
    cFEOption4DRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListTableRow(option, labelId, choices, count) {}
    virtual ~cFEOption4DRow() {}

    virtual void Load();
    virtual void Store();
};

// OPTION_53, on or off.
class cFEOption53Row : public cFEListTableRow {
public:
    cFEOption53Row(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFEListTableRow(option, labelId, choices, count) {}
    virtual ~cFEOption53Row() {}

    virtual void Load();
    virtual void Store();
};

// Which half of the inning a scenario starts in.
class cFEHalfInningRow : public cFESettingTableRow {
public:
    cFEHalfInningRow(eFEOption option, int labelId, const cFEOptionChoice* choices, int count)
        : cFESettingTableRow(option, labelId, choices, count) {}
};

// A row that steps through a range of numbers.
class cFENumberRow : public cFEOptionRow {
public:
    cFENumberRow(eFEOption option, int labelId, int first, int last, int step);
    virtual ~cFENumberRow() {}

    virtual int GetIndex() { return mNumber; }
    virtual void SetIndex(int index) {
        mNumber = index;
        ShowNumber();
    }
    virtual int GetValue() { return GetIndex(); }
    virtual void SelectValue(int value) { SetIndex(value); }
    virtual void Load();
    virtual void Store();
    virtual void Refresh();
    virtual void OnSpin(int direction);

    // Writes the number.
    virtual void ShowNumber();

private:
    int mFirst;
    int mLast;
    int mStep;
    int mNumber;
};

// A number that is written with "%" after it.
class cFEPercentRow : public cFENumberRow {
public:
    cFEPercentRow(eFEOption option, int labelId, int first, int last, int step)
        : cFENumberRow(option, labelId, first, last, step) {}
    virtual ~cFEPercentRow() {}

    virtual void ShowNumber();
};

// A number that is written as how far it is from the middle.
class cFETuningRow : public cFENumberRow {
public:
    cFETuningRow(eFEOption option, int labelId, int first, int last, int step)
        : cFENumberRow(option, labelId, first, last, step) {}
    virtual ~cFETuningRow() {}

    virtual void ShowNumber();
};

// A row that steps through the players a scenario can start with.
class cFEPlayerRow : public cFEOptionRow {
public:
    cFEPlayerRow(eFEOption option, int labelId, int unk);
    virtual ~cFEPlayerRow() {}

    virtual int GetIndex() { return mPlayerID; }
    virtual void SetIndex(int index) {
        mPlayerID = index;
        ShowName();
    }
    virtual int GetValue() { return GetIndex(); }
    virtual void SelectValue(int value) { SetIndex(value); }
    virtual void Load();
    virtual void Store();
    virtual void Refresh();
    virtual void OnSpin(int direction);

    // Writes the player's name.
    virtual void ShowName();

private:
    int mPlayerID; // His database key, 0 for nobody.
};

// Makes the rows, and finds those that others depend on.
class cFEOptionRows {
public:
    cFEOptionRows();
    virtual ~cFEOptionRows() {}

    // The one maker of rows, created on first use.
    static cFEOptionRows* Get();
    static void Destroy();

    cFEOptionRow* Create(eFEOption option);
    // The row made last for an option, or 0. Only the rows up to OPTION_29 and three others are
    // remembered.
    cFEOptionRow* Find(eFEOption option);
    void Clear();

private:
    static cFEOptionRows* sRows;

    // The lists of the rows.
    static const cFEOptionChoice sOffOn[];
    static const cFEOptionChoice sNoYes[];
    static const cFEOptionChoice sOption13Choices[];
    static const cFEOptionChoice sOption50Choices[];
    static const cFEOptionChoice sInningsChoices[];
    static const cFEOptionChoice sOption22Choices[];
    static const cFEOptionChoice sOption02Choices[];
    static const cFEOptionChoice sOption03Choices[];
    static const cFEOptionChoice sOption04Choices[];
    static const cFEOptionChoice sInjuriesChoices[];
    static const cFEOptionChoice sSuspensionsChoices[];
    static const cFEOptionChoice sOption06Choices[];
    static const cFEOptionChoice sOption07Choices[];
    static const cFEOptionChoice sModeChoices[];
    static const cFEOptionChoice sDifficultyChoices[];
    static const cFEOptionChoice sOption0DChoices[];
    static const cFEOptionChoice sOption0EChoices[];
    static const cFEOptionChoice sOption0FChoices[];
    static const cFEOptionChoice sOption14Choices[];
    static const cFEOptionChoice sVolumeChoices[];
    static const cFEOptionChoice sOption2FChoices[];
    static const cFEOptionChoice sOption30Choices[];
    static const cFEOptionChoice sOption31Choices[];
    static const cFEOptionChoice sOption33Choices[];
    static const cFEOptionChoice sOption34Choices[];
    static const cFEOptionChoice sHalfInningChoices[];
    static const cFEOptionChoice sSeasonLengthChoices[];
    static const cFEOptionChoice sOption1BChoices[];
    static const cFEOptionChoice sOption19Choices[];
    static const cFEOptionChoice sDeliveryChoices[];
    static const cFEOptionChoice sThrowsChoices[];

    cFEOptionRow* mRows[NUM_CACHED_OPTIONS];
    int mUnkA8;
    cFEOptionRow* mOption50;
    cFEOptionRow* mOption51;
    cFEOptionRow* mOption53;
};

#endif
