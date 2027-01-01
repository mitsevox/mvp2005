#include "common/frontend/feoptionrow.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/audio/audio.h"

#include <stdio.h>

// The texts of the tuning numbers. The last ones say the same and have no row.
static const int sTuningLabels[] = {
    1445, 1391, 1392, 1409, 1415, 1393, 1394, 1375, 1374, 1400, 1418, 1401, 1419, 20315, 20316,
    23741, 23742, 23754, 1379, 1380, 1378, 1404, 1405, 1410, 1406, 1413, 1412, 1414, 1434, 1435,
    1433, 1446, 1403, 1411, 1416, 1417, 1436, 1437, 1438, 1439, 1429, 1387, 1388, 1389, 1390, 1373,
    18274, 18274, 18274, 18274, 18274, 18274, 18274, 18274, 18274, 18274, 18274, 18274, 18274,
    18274
};

cFEGridGroup* cFEOptionRow::sGrid = 0;
cGameSettings* cFEOptionRow::sSettings = 0;
cFEOptionRows* cFEOptionRows::sRows = 0;

// Every option of the game's settings has its own member; the tuning numbers are a table.
int GetOption(eFEOption option, const cGameSettings* settings) {
    int side = 0;
    if (option >= OPTION_TUNING_0 && option <= OPTION_LAST_TUNING)
        return settings->GetTuning(option - OPTION_TUNING_0, 0, true);

    switch (option) {
    case OPTION_INNINGS:
        return settings->mInningLimit;
    case OPTION_MODE:
        return settings->mMode;
    case OPTION_02:
        return settings->GetBattingView();
    case OPTION_03:
        return settings->GetBattingView();
    case OPTION_04:
        return settings->GetFieldingView();
    case OPTION_05:
        return settings->GetStrikeZoneShown();
    case OPTION_06:
        return settings->GetZoneCellsSetting();
    case OPTION_07:
        return settings->GetPitchCursorSetting();
    case OPTION_08:
        return settings->GetLandingSpotSetting();
    case OPTION_09:
        return settings->GetHitLineShown();
    case OPTION_0A:
        return settings->GetThrowMeterShown();
    case OPTION_0B:
        return settings->GetPlayerNamesShown();
    case OPTION_0C:
        return settings->GetPlayerIconsShown();
    case OPTION_0D:
        return settings->GetReplaySetting();
    case OPTION_0E:
        return settings->GetCheckedSwingErrors();
    case OPTION_0F:
        return settings->GetNoMissedSwingReplay();
    case OPTION_INJURIES:
        return settings->mInjuries;
    case OPTION_SUSPENSIONS:
        return settings->mSuspensions;
    case OPTION_FIELDING_ERRORS:
        return settings->mFieldingErrors;
    case OPTION_14:
        return settings->mDesignatedHitterRule;
    case OPTION_15:
        return settings->mTradeDeadline;
    case OPTION_16:
        return settings->mCpuInitiatedTrades;
    case OPTION_17:
        return settings->mFairTrades;
    case OPTION_18:
        return settings->mUsesBudget;
    case OPTION_19:
        return settings->mBudgetDifficulty;
    case OPTION_1A:
        return settings->mHasOwnerNews;
    case OPTION_1B:
        return settings->GetBatterCard();
    case OPTION_1C:
        return settings->mUnk4C;
    case OPTION_1D:
        return settings->mUnk48;
    case OPTION_1E:
        return settings->mUnk1EC;
    case OPTION_1F:
        return settings->mPlayersTire;
    case OPTION_RATING_BOOST:
        return settings->mUseRatingBoost;
    case OPTION_21:
        return settings->mUnk18C;
    case OPTION_22:
        return settings->mUnk190;
    case OPTION_23:
        return settings->GetPitchTrailSetting();
    case OPTION_24:
        return settings->mUnk188;
    case OPTION_13:
    case OPTION_25:
        return settings->mUnk10;
    case OPTION_26:
        return settings->mUnk148;
    case OPTION_27:
        return settings->mUnk14C;
    case OPTION_28:
        return settings->mUnk230;
    case OPTION_29:
        return settings->GetOldFilmShown();
    case OPTION_DIFFICULTY:
        return settings->mDifficulty[0];
    case OPTION_RUMBLE_1:
        return settings->GetRumble(0);
    case OPTION_RUMBLE_2:
        return settings->GetRumble(1);
    case OPTION_RUMBLE_3:
        return settings->GetRumble(2);
    case OPTION_RUMBLE_4:
        return settings->GetRumble(3);
    case OPTION_2F:
        return settings->mUnk15C[side];
    case OPTION_30:
        return settings->mUnk164[side];
    case OPTION_31:
        return settings->mShowdownGoal[side];
    case OPTION_32:
        return settings->mUnk16C[side];
    case OPTION_33:
        return settings->mUnk174[0];
    case OPTION_34:
        return settings->mUnk17C[side];
    case OPTION_SCENARIO_INNING:
        return settings->mScenarioInning;
    case OPTION_SCENARIO_HALF:
        return settings->mScenarioBottom;
    case OPTION_SCENARIO_OUTS:
        return settings->mScenarioOuts;
    case OPTION_SCENARIO_STRIKES:
        return settings->mScenarioStrikes;
    case OPTION_SCENARIO_BALLS:
        return settings->mScenarioBalls;
    case OPTION_SCENARIO_RUNS_1:
        return settings->mScenarioRuns[0];
    case OPTION_SCENARIO_RUNS_2:
        return settings->mScenarioRuns[1];
    case OPTION_SCENARIO_PITCHER_1:
        return settings->mScenarioPlayers[kScenarioFirstPitcher];
    case OPTION_SCENARIO_PITCHER_2:
        return settings->mScenarioPlayers[kScenarioSecondPitcher];
    case OPTION_SCENARIO_STAMINA_1:
        return settings->mScenarioPitcherStamina[0];
    case OPTION_SCENARIO_STAMINA_2:
        return settings->mScenarioPitcherStamina[1];
    case OPTION_SCENARIO_BATTER:
        return settings->mScenarioPlayers[kScenarioBatter];
    case OPTION_SCENARIO_OTHER_BATTER:
        return settings->mScenarioPlayers[kScenarioNextBatter];
    case OPTION_SCENARIO_RUNNER_1:
        return settings->mScenarioPlayers[kScenarioRunnerFirst];
    case OPTION_SCENARIO_RUNNER_2:
        return settings->mScenarioPlayers[kScenarioRunnerSecond];
    case OPTION_SCENARIO_RUNNER_3:
        return settings->mScenarioPlayers[kScenarioRunnerThird];
    }
    return 0;
}

// The options that both sides share are stored for each of them.
void SetOption(eFEOption option, cGameSettings* settings, int value) {
    if (option >= OPTION_TUNING_0 && option <= OPTION_LAST_TUNING) {
        settings->SetTuning(option - OPTION_TUNING_0, value, 0, true);
        return;
    }

    switch (option) {
    case OPTION_INNINGS:
        settings->mInningLimit = value;
        break;
    case OPTION_MODE:
        settings->mMode = value;
        break;
    case OPTION_02:
        settings->mBattingView = value;
        break;
    case OPTION_03:
        settings->mBattingView = value;
        break;
    case OPTION_04:
        settings->mFieldingView = value;
        break;
    case OPTION_05:
        settings->mStrikeZoneShown = value;
        break;
    case OPTION_06:
        settings->mZoneCellsSetting = value;
        break;
    case OPTION_07:
        settings->mPitchCursorSetting = value;
        break;
    case OPTION_08:
        settings->mLandingSpotShown = value;
        break;
    case OPTION_09:
        settings->mHitLineShown = value;
        break;
    case OPTION_0A:
        settings->mThrowMeterShown = value;
        break;
    case OPTION_0B:
        settings->mPlayerNamesShown = value;
        break;
    case OPTION_0C:
        settings->mPlayerIconsShown = value;
        break;
    case OPTION_0D:
        settings->mReplaySetting = value;
        break;
    case OPTION_0E:
        settings->mCheckedSwingErrors = value;
        break;
    case OPTION_0F:
        settings->mNoMissedSwingReplay = value;
        break;
    case OPTION_INJURIES:
        settings->mInjuries = value;
        break;
    case OPTION_SUSPENSIONS:
        settings->mSuspensions = value;
        break;
    case OPTION_FIELDING_ERRORS:
        settings->mFieldingErrors = value;
        break;
    case OPTION_14:
        settings->mDesignatedHitterRule = value;
        break;
    case OPTION_15:
        settings->mTradeDeadline = value;
        break;
    case OPTION_16:
        settings->mCpuInitiatedTrades = value;
        break;
    case OPTION_17:
        settings->mFairTrades = value;
        break;
    case OPTION_18:
        settings->mUsesBudget = value;
        break;
    case OPTION_19:
        settings->mBudgetDifficulty = value;
        break;
    case OPTION_1A:
        settings->mHasOwnerNews = value;
        break;
    case OPTION_1B:
        settings->mBatterCard = value;
        break;
    case OPTION_1C:
        settings->mUnk4C = value;
        break;
    case OPTION_1D:
        settings->mUnk48 = value;
        break;
    case OPTION_1E:
        settings->mUnk1EC = value;
        break;
    case OPTION_1F:
        settings->mPlayersTire = value;
        break;
    case OPTION_RATING_BOOST:
        settings->mUseRatingBoost = value;
        break;
    case OPTION_21:
        settings->mUnk18C = value;
        break;
    case OPTION_22:
        settings->mUnk190 = value;
        break;
    case OPTION_23:
        settings->mShowPitchTrail = value;
        break;
    case OPTION_24:
        settings->mUnk188 = value;
        break;
    case OPTION_13:
    case OPTION_25:
        settings->mUnk10 = value;
        break;
    case OPTION_26:
        settings->mUnk148 = value;
        break;
    case OPTION_27:
        settings->mUnk14C = value;
        break;
    case OPTION_28:
        settings->mUnk230 = value;
        break;
    case OPTION_29:
        settings->mOldFilmShown = value;
        break;
    case OPTION_DIFFICULTY:
        settings->mDifficulty[0] = value;
        settings->mDifficulty[1] = value;
        break;
    case OPTION_RUMBLE_1:
        settings->SetRumble(0, value);
        break;
    case OPTION_RUMBLE_2:
        settings->SetRumble(1, value);
        break;
    case OPTION_RUMBLE_3:
        settings->SetRumble(2, value);
        break;
    case OPTION_RUMBLE_4:
        settings->SetRumble(3, value);
        break;
    case OPTION_2F:
        settings->mUnk15C[0] = value;
        settings->mUnk15C[1] = value;
        break;
    case OPTION_30:
        settings->mUnk164[0] = value;
        settings->mUnk164[1] = value;
        break;
    case OPTION_31:
        settings->mShowdownGoal[0] = value;
        settings->mShowdownGoal[1] = value;
        break;
    case OPTION_32:
        settings->mUnk16C[0] = value;
        settings->mUnk16C[1] = value;
        break;
    case OPTION_33:
        settings->mUnk174[0] = value;
        settings->mUnk174[1] = value;
        break;
    case OPTION_34:
        settings->mUnk17C[0] = value;
        settings->mUnk17C[1] = value;
        break;
    case OPTION_SCENARIO_INNING:
        settings->mScenarioInning = value;
        break;
    case OPTION_SCENARIO_HALF:
        settings->mScenarioBottom = value;
        break;
    case OPTION_SCENARIO_OUTS:
        settings->mScenarioOuts = value;
        break;
    case OPTION_SCENARIO_STRIKES:
        settings->mScenarioStrikes = value;
        break;
    case OPTION_SCENARIO_BALLS:
        settings->mScenarioBalls = value;
        break;
    case OPTION_SCENARIO_RUNS_1:
        settings->mScenarioRuns[0] = value;
        break;
    case OPTION_SCENARIO_RUNS_2:
        settings->mScenarioRuns[1] = value;
        break;
    case OPTION_SCENARIO_PITCHER_1:
        settings->mScenarioPlayers[kScenarioFirstPitcher] = value;
        break;
    case OPTION_SCENARIO_PITCHER_2:
        settings->mScenarioPlayers[kScenarioSecondPitcher] = value;
        break;
    case OPTION_SCENARIO_STAMINA_1:
        settings->mScenarioPitcherStamina[0] = value;
        break;
    case OPTION_SCENARIO_STAMINA_2:
        settings->mScenarioPitcherStamina[1] = value;
        break;
    case OPTION_SCENARIO_BATTER:
        settings->mScenarioPlayers[kScenarioBatter] = value;
        break;
    case OPTION_SCENARIO_OTHER_BATTER:
        settings->mScenarioPlayers[kScenarioNextBatter] = value;
        break;
    case OPTION_SCENARIO_RUNNER_1:
        settings->mScenarioPlayers[kScenarioRunnerFirst] = value;
        break;
    case OPTION_SCENARIO_RUNNER_2:
        settings->mScenarioPlayers[kScenarioRunnerSecond] = value;
        break;
    case OPTION_SCENARIO_RUNNER_3:
        settings->mScenarioPlayers[kScenarioRunnerThird] = value;
        break;
    }
}

// The settings keep a volume as a byte.
float GetVolumeOption(eFEOption option, const cGameSettings* settings) {
    switch (option) {
    case OPTION_VOLUME_0:
        return settings->mVolumes.GetVolume(0) / 255.0f;
    case OPTION_VOLUME_3:
        return settings->mVolumes.GetVolume(3) / 255.0f;
    case OPTION_VOLUME_1:
        return settings->mVolumes.GetVolume(1) / 255.0f;
    case OPTION_VOLUME_4:
        return settings->mVolumes.GetVolume(4) / 255.0f;
    case OPTION_VOLUME_2:
        return settings->mVolumes.GetVolume(2) / 255.0f;
    }
    return 0.0f;
}

// Changes the settings and what is playing now.
void SetVolumeOption(eFEOption option, cGameSettings* settings, float volume) {
    switch (option) {
    case OPTION_VOLUME_0:
        settings->SetVolume(0, volume);
        FrontendAudio::Get()->SetGroupVolume(0, volume, true);
        break;
    case OPTION_VOLUME_3:
        settings->SetVolume(3, volume);
        FrontendAudio::Get()->SetGroupVolume(3, volume, true);
        break;
    case OPTION_VOLUME_1:
        settings->SetVolume(1, volume);
        FrontendAudio::Get()->SetGroupVolume(1, volume, true);
        break;
    case OPTION_VOLUME_4:
        settings->SetVolume(4, volume);
        FrontendAudio::Get()->SetGroupVolume(4, volume, true);
        break;
    case OPTION_VOLUME_2:
        settings->SetVolume(2, volume);
        FrontendAudio::Get()->SetGroupVolume(2, volume, true);
        break;
    }
}

// The row's cell in the table.
cFEGroup* cFEOptionRow::GetGroup() {
    return sGrid->GetCell(mRow, 0);
}

// The line of text that says what the row changes.
cFETextButton* cFEOptionRow::GetLabel() {
    return sGrid->GetCell(mRow, 0)->GetPath("TEXT")->AsTextButton();
}

// The text between the arrows.
cFETextList* cFEOptionRow::GetTextList() {
    return GetSpinGroup()->GetPath("TEXTLIST")->AsTextList();
}

// The two arrows.
cFESpinGroup* cFEOptionRow::GetSpinGroup() {
    return sGrid->GetCell(mRow, 0)->GetPath("SG")->AsSpinGroup();
}

// While the menu is open the row is written again; what is picked moves back if it is now past the
// end.
void cFEOptionRow::SetCount(int count) {
    if (mCount != count) {
        mCount = count;
        if (sGrid) {
            if (GetIndex() >= mCount)
                SetIndex(mCount - 1);
            Refresh();
            if (mCount == 1) {
                if (GetGroup()->mEnabled)
                    GetGroup()->SetEnabled(false);
            } else if (!GetGroup()->mEnabled) {
                GetGroup()->SetEnabled(true);
            }
        }
    }
}

// Which text of the list shows.
int cFEListRow::GetIndex() {
    return GetTextList()->GetIndex();
}

// Shows another text of the list.
void cFEListRow::SetIndex(int index) {
    GetTextList()->SetIndex(index);
    OnChanged();
}

// The value of the text that shows.
int cFEListRow::GetValue() {
    return GetTextList()->GetValue();
}

// Shows the text that has the value; the first one if none has it.
void cFEListRow::SelectValue(int value) {
    if (GetTextList()->FindValue(value) == -1)
        GetTextList()->SetIndex(0);
    else
        GetTextList()->SelectValue(value);
    OnChanged();
}

// Writes the texts of the list. A row with only one to pick from is grayed out.
void cFEListRow::Refresh() {
    GetLabel()->SetTextId(mLabelId);
    cFETextList* list = GetTextList();
    list->Clear();
    for (int index = 0; index < mCount; ++index)
        list->Add(GetTextIdAt(index), GetValueAt(index));
    if (mCount == 1)
        GetGroup()->SetEnabled(false);
}

// Shows what the settings say.
void cFESettingRow::Load() {
    SelectValue(GetOption(mOption, sSettings));
}

// Puts what shows into the settings.
void cFESettingRow::Store() {
    cFETextList* list = GetTextList();
    SetOption(mOption, sSettings, list->GetValue());
}

// Shows the text that has the value; the first one if none has it.
void cFEOption03Row::SelectValue(int value) {
    if (GetTextList()->FindValue(value) == -1)
        GetTextList()->SetIndex(0);
    else
        GetTextList()->SelectValue(value);
    OnChanged();
}

// Picks the mode that goes with the difficulty, if the menu has a row for it.
void cFEDifficultyRow::OnChanged() {
    cFEOptionRow* mode = cFEOptionRows::Get()->Find(OPTION_MODE);
    int difficulty = GetValue();
    if (mode) {
        switch (difficulty) {
        case 0:
            mode->SelectValue(2);
            break;
        case 1:
            mode->SelectValue(1);
            break;
        case 2:
            mode->SelectValue(1);
            break;
        case 3:
            mode->SelectValue(0);
            break;
        }
    }
    mDifficulty = GetValue();
}

// A locked row says "Off" whatever its value is.
void cFEOption0ARow::SetLocked(bool locked) {
    mLocked = locked;
    if (locked) {
        GetTextList()->SetTextId(1003);
        GetGroup()->SetEnabled(false);
    } else {
        GetTextList()->SetIndex(GetTextList()->GetIndex());
        GetGroup()->SetEnabled(true);
    }
}

// In mode 3 OPTION_0A cannot be changed.
void cFEModeRow::OnChanged() {
    cFEOption0ARow* row = (cFEOption0ARow*)cFEOptionRows::Get()->Find(OPTION_0A);
    if (row) {
        if (GetValue() == 3)
            row->SetLocked(true);
        else if (!row->GetGroup()->mEnabled)
            row->SetLocked(false);
    }
}

// Shows the volume as a step from 0 to 5.
void cFEVolumeRow::Load() {
    float volume = GetVolumeOption(mOption, sSettings);
    SelectValue((int)(volume * 5.0f + 0.5f));
}

// Sets the volume from the step that shows.
void cFEVolumeRow::Store() {
    cFETextList* list = GetTextList();
    float volume = list->GetValue() * 0.2f;
    SetVolumeOption(mOption, sSettings, volume);
}

// Shows the length the front end keeps.
void cFESeasonLengthRow::Load() {
    SelectValue(cFESettings::Get()->mData.mUnk520);
}

// Keeps the length that shows.
void cFESeasonLengthRow::Store() {
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->mUnk520 = GetValue();
}

// Has no entries until it is written.
cFEUserProfileRow::cFEUserProfileRow(eFEOption option) : cFEOptionRow(option, 15342, 0) {}

// Shows the profile that is in use.
void cFEUserProfileRow::Load() {
    SelectValue(gDatabase->GetSelectedStoredRow());
    ShowName();
}

// The screen itself loads the profile that was picked.
void cFEUserProfileRow::Store() {}

// Makes the list as long as there are stored profiles; the first entry is for none.
void cFEUserProfileRow::Refresh() {
    GetLabel()->SetTextId(mLabelId);
    cFETextList* list = GetTextList();
    list->Clear();
    int count = gDatabase->GetStoredRowCount();
    list->Add(16309, -1);
    for (int index = 0; index < count; ++index)
        list->Add(8, index);
    SetCount(count + 1);
    ShowName();
}

// Writes the name of the profile that shows now.
void cFEUserProfileRow::OnSpin(int direction) {
    ShowName();
}

// Writes the profile's name over the text of the list.
void cFEUserProfileRow::ShowName() {
    unsigned short name[9];
    int profile = GetValue();
    if (profile == -1) {
        GetTextList()->SetTextId(16309);
    } else {
        gDatabase->CopyRowLabel(profile, name, 0);
        GetTextList()->SetText(name);
    }
}

// Shows the choice the front end keeps.
void cFEOption4ERow::Load() {
    SelectValue(cFESettings::Get()->mData.mFantasyDraftMode);
}

// Keeps the choice that shows.
void cFEOption4ERow::Store() {
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->SetFantasyDraftMode(GetValue());
}

// Has five entries, whatever the table says.
void cFEOption4ERow::Refresh() {
    GetLabel()->SetTextId(mLabelId);
    cFETextList* list = GetTextList();
    list->Clear();
    list->Add(1001, 0);
    list->Add(18140, 1);
    list->Add(18141, 2);
    list->Add(18142, 3);
    list->Add(23723, 4);
}

// OPTION_50 only means something when this one is on.
void cFEOption4ERow::OnChanged() {
    cFEOptionRow* row = cFEOptionRows::Get()->Find(OPTION_50);
    sGrid->SetRowEnabled(row->mRow, GetValue() != 0);
    row->GetSpinGroup()->SetArrowsVisible(GetValue() != 0);
}

// Shows the choice the front end keeps.
void cFEOption4FRow::Load() {
    SelectValue(cFESettings::Get()->mData.mStaffDraftMode);
}

// Keeps the choice that shows.
void cFEOption4FRow::Store() {
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->SetStaffDraftMode(GetValue());
}

// Has two entries, off and on.
void cFEOption4FRow::Refresh() {
    GetLabel()->SetTextId(mLabelId);
    cFETextList* list = GetTextList();
    list->Clear();
    list->Add(1001, 0);
    list->Add(1000, 1);
}

// OPTION_51 only means something when this one is on.
void cFEOption4FRow::OnChanged() {
    cFEOptionRow* row = cFEOptionRows::Get()->Find(OPTION_51);
    sGrid->SetRowEnabled(row->mRow, GetValue() != 0);
    row->GetSpinGroup()->SetArrowsVisible(GetValue() != 0);
}

// Shows the choice the front end keeps for this one of the two.
void cFEOption50Row::Load() {
    if (mSecond)
        SelectValue(cFESettings::Get()->mData.mStaffDraftOrder);
    else
        SelectValue(cFESettings::Get()->mData.mFantasyDraftOrder);
}

// Keeps the choice that shows.
void cFEOption50Row::Store() {
    if (mSecond) {
        cFEScreenData* data = &cFESettings::Get()->mData;
        data->mStaffDraftOrder = GetValue();
    } else {
        cFEScreenData* data = &cFESettings::Get()->mData;
        data->mFantasyDraftOrder = GetValue();
    }
}

// Shows whether it is on.
void cFEOption4DRow::Load() {
    SelectValue(cFESettings::Get()->mData.mUnk524);
}

// Keeps whether it is on.
void cFEOption4DRow::Store() {
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->mUnk524 = GetValue() == 1;
}

// Shows whether it is on.
void cFEOption53Row::Load() {
    SelectValue(cFESettings::Get()->mData.mUnk528);
}

// Keeps whether it is on.
void cFEOption53Row::Store() {
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->mUnk528 = GetValue() == 1;
}

// Starts at 0 until the settings are read.
cFENumberRow::cFENumberRow(eFEOption option, int labelId, int first, int last, int step)
    : cFEOptionRow(option, labelId, last / step), mFirst(first), mLast(last), mStep(step),
      mNumber(0) {}

// Shows what the settings say.
void cFENumberRow::Load() {
    int value = GetOption(mOption, sSettings);
    SetIndex(value);
}

// Puts the number into the settings.
void cFENumberRow::Store() {
    SetOption(mOption, sSettings, GetIndex());
}

// The list has one entry, which the number is written over.
void cFENumberRow::Refresh() {
    GetLabel()->SetTextId(mLabelId);
    cFETextList* list = GetTextList();
    list->Clear();
    list->Add(8, 0);
    ShowNumber();
}

// Goes a step on or back; past an end it starts over at the other one.
void cFENumberRow::OnSpin(int direction) {
    if (direction == 0) {
        mNumber -= mStep;
        if (mNumber < mFirst)
            mNumber = mLast;
    } else if (direction == 1) {
        mNumber += mStep;
        if (mNumber > mLast)
            mNumber = mFirst;
    }
    ShowNumber();
}

// Writes the number as it is.
void cFENumberRow::ShowNumber() {
    char text[32];
    sprintf(text, "%d", mNumber);
    GetTextList()->SetText(text);
}

// The middle of the range is written as 0.
void cFETuningRow::ShowNumber() {
    char text[32];
    int middle = mCount / 2;
    sprintf(text, "%d", GetIndex() - middle);
    GetTextList()->SetText(text);
}

// Writes the number as a percentage.
void cFEPercentRow::ShowNumber() {
    char text[32];
    sprintf(text, "%d%%", GetIndex());
    GetTextList()->SetText(text);
}

// Says it has 25 entries, as many as a club has players. The last argument is not used.
cFEPlayerRow::cFEPlayerRow(eFEOption option, int labelId, int unk)
    : cFEOptionRow(option, labelId, 25) {}

// Shows the player the settings say.
void cFEPlayerRow::Load() {
    int value = GetOption(mOption, sSettings);
    SetIndex(value);
}

// Puts the player into the settings.
void cFEPlayerRow::Store() {
    SetOption(mOption, sSettings, GetIndex());
}

// A place without a player, or with one who is not in the database, says so.
void cFEPlayerRow::ShowName() {
    unsigned short name[128];
    if (mPlayerID && gDatabase->HasAuxiliaryKey(mPlayerID)) {
        FormatPlayerName(name, mPlayerID, FENAME_INITIAL);
        GetTextList()->SetText(name);
    } else {
        GetTextList()->SetTextId(1367);
    }
}

// Goes to the next or the last player who can have the place: the pitchers for a pitcher, the
// batting order for the others. A base can also be empty.
void cFEPlayerRow::OnSpin(int direction) {
    int step = 0;
    cGameSettings* settings = gDatabase->GetSavedGameOptions();
    cBackend* game = gGameStore->mGames[0];
    switch (direction) {
    case 0:
        step = -1;
        break;
    case 1:
        step = 1;
        break;
    }

    int side = settings->mScenarioBottom == 0;
    cInGameTeam* team;
    if (mOption == OPTION_SCENARIO_OTHER_BATTER)
        team = &game->mGame.mState->mTeams[side ^ 1];
    else if (mOption == OPTION_SCENARIO_PITCHER_1)
        team = &game->mGame.mState->mTeams[0];
    else if (mOption == OPTION_SCENARIO_PITCHER_2)
        team = &game->mGame.mState->mTeams[1];
    else
        team = &game->mGame.mState->mTeams[side];

    int spot;
    switch (mOption) {
    case OPTION_SCENARIO_PITCHER_1:
    case OPTION_SCENARIO_PITCHER_2: {
        int index = team->FindRosterIndex(mPlayerID, 1);
        int count = team->mRosterCount;
        int tries = 0;
        do {
            index = (index + step + count) % count;
            int playerID = team->mPlayers.mEntries[(unsigned char)index].mPlayerID;
            if (gDatabase->IsPitcher(playerID)) {
                mPlayerID = playerID;
                team->SetPitcher(playerID);
                break;
            }
            ++tries;
        } while (tries < 100);
        break;
    }
    case OPTION_SCENARIO_OTHER_BATTER: {
        spot = (unsigned char)team->FindLineupSpot(team->FindRosterIndex(mPlayerID, 1));
        unsigned int count = team->mLineup.mOrder.GetCount();
        spot = (spot + step + count) % count;
        mPlayerID = team->GetBatter(spot);
        break;
    }
    case OPTION_SCENARIO_BATTER: {
        spot = (unsigned char)team->FindLineupSpot(team->FindRosterIndex(mPlayerID, 1));
        unsigned int count = team->mLineup.mOrder.GetCount();
        spot = (spot + step + count) % count;
        mPlayerID = team->GetBatter(spot);
        break;
    }
    case OPTION_SCENARIO_RUNNER_1:
    case OPTION_SCENARIO_RUNNER_2:
    case OPTION_SCENARIO_RUNNER_3: {
        int count = team->mLineup.mOrder.GetCount();
        if (mPlayerID == 0) {
            mPlayerID = team->GetBatter(step <= 0 ? count - 1 : 0);
        } else {
            spot = (unsigned char)team->FindLineupSpot(team->FindRosterIndex(mPlayerID, 1));
            if ((step < 0 && spot == 0) || (step > 0 && spot == count - 1)) {
                mPlayerID = 0;
            } else {
                spot = (unsigned int)(spot + step + count) % count;
                mPlayerID = team->GetBatter(spot);
            }
        }
        break;
    }
    }
    ShowName();
}

// The list has one entry, which the name is written over.
void cFEPlayerRow::Refresh() {
    GetLabel()->SetTextId(mLabelId);
    cFETextList* list = GetTextList();
    list->Clear();
    list->Add(8, 0);
    ShowName();
}

// The lists of the rows: values and the ids of their texts.
const cFEOptionChoice cFEOptionRows::sOffOn[] = {{0, 1003}, {1, 1002}};
const cFEOptionChoice cFEOptionRows::sNoYes[] = {{0, 1001}, {1, 1000}};
const cFEOptionChoice cFEOptionRows::sOption13Choices[] = {{0, 1005}, {1, 1006}};
const cFEOptionChoice cFEOptionRows::sOption50Choices[] = {{0, 15505}, {1, 15504}, {2, 15506}};
const cFEOptionChoice cFEOptionRows::sInningsChoices[] = {
    {1, 612}, {3, 614}, {5, 616}, {7, 618}, {9, 3019}
};
const cFEOptionChoice cFEOptionRows::sOption22Choices[] = {
    {4, 3014}, {5, 3015}, {6, 3016}, {7, 3017}, {8, 3018}
};
const cFEOptionChoice cFEOptionRows::sOption02Choices[] = {
    {0, 14964}, {1, 14965}, {2, 14966}, {3, 14967}, {4, 14968}, {5, 14972}, {6, 14973}, {7, 14974},
    {8, 14975}, {9, 14976}, {10, 23671}
};
const cFEOptionChoice cFEOptionRows::sOption03Choices[] = {
    {0, 14964}, {1, 14965}, {2, 14966}, {3, 14967}, {4, 14968}, {5, 14972}
};
const cFEOptionChoice cFEOptionRows::sOption04Choices[] = {{0, 14961}, {1, 14962}, {2, 14963}};
const cFEOptionChoice cFEOptionRows::sInjuriesChoices[] = {{0, 1003}, {1, 1002}, {2, 16460}};
const cFEOptionChoice cFEOptionRows::sSuspensionsChoices[] = {{0, 1003}, {1, 1002}, {2, 16460}};
const cFEOptionChoice cFEOptionRows::sOption06Choices[] = {{0, 1003}, {1, 1002}, {2, 14556}};
const cFEOptionChoice cFEOptionRows::sOption07Choices[] = {{0, 1003}, {1, 1002}, {2, 14556}};
const cFEOptionChoice cFEOptionRows::sModeChoices[] = {
    {3, 13208}, {2, 13207}, {1, 13206}, {0, 13205}
};
const cFEOptionChoice cFEOptionRows::sDifficultyChoices[] = {
    {0, 3208}, {1, 3209}, {2, 3210}, {3, 19818}
};
const cFEOptionChoice cFEOptionRows::sOption0DChoices[] = {
    {0, 22319}, {1, 22320}, {2, 22321}, {3, 22322}
};
const cFEOptionChoice cFEOptionRows::sOption0EChoices[] = {
    {0, 22319}, {1, 22320}, {2, 22321}, {3, 22322}, {4, 22323}
};
const cFEOptionChoice cFEOptionRows::sOption0FChoices[] = {{0, 1002}, {1, 1003}};
const cFEOptionChoice cFEOptionRows::sOption14Choices[] = {
    {0, 1200}, {1, 1201}, {2, 1202}, {3, 9735}
};
const cFEOptionChoice cFEOptionRows::sVolumeChoices[] = {
    {0, 3010}, {1, 612}, {2, 3012}, {3, 614}, {4, 3014}, {5, 3015}
};
const cFEOptionChoice cFEOptionRows::sOption2FChoices[] = {{0, 16660}, {1, 16661}, {2, 16663}};
const cFEOptionChoice cFEOptionRows::sOption30Choices[] = {
    {0, 16664}, {1, 16665}, {2, 16666}, {3, 16667}
};
const cFEOptionChoice cFEOptionRows::sOption31Choices[] = {
    {0, 14638}, {1, 14639}, {2, 14640}, {3, 14641}
};
const cFEOptionChoice cFEOptionRows::sOption33Choices[] = {{0, 14642}, {1, 14646}};
const cFEOptionChoice cFEOptionRows::sOption34Choices[] = {{0, 3450}, {1, 3451}};
const cFEOptionChoice cFEOptionRows::sHalfInningChoices[] = {{0, 1354}, {1, 1355}};
const cFEOptionChoice cFEOptionRows::sSeasonLengthChoices[] = {
    {162, 6735}, {15, 6732}, {30, 6733}, {60, 6734}
};
const cFEOptionChoice cFEOptionRows::sOption1BChoices[] = {{0, 3109}, {1, 3108}, {2, 3110}};
const cFEOptionChoice cFEOptionRows::sOption19Choices[] = {{1, 22538}, {2, 22537}, {0, 22539}};
const cFEOptionChoice cFEOptionRows::sDeliveryChoices[] = {
    {0, 14914}, {1, 14915}, {2, 14916}, {3, 14917}, {4, 14918}, {5, 14919}, {6, 14920}, {7, 14921},
    {8, 14922}, {9, 14923}, {24, 14924}, {53, 10156}, {54, 10157}, {55, 10158}, {14, 10118},
    {57, 23954}, {35, 10140}, {50, 10152}, {33, 10105}, {36, 10141}, {19, 10137}, {20, 10121},
    {42, 10128}, {56, 10155}, {51, 10153}, {12, 14938}, {10, 10102}, {46, 10148}, {16, 10103},
    {25, 10108}, {13, 10104}, {47, 10149}, {15, 10107}, {40, 10145}, {41, 10135}, {39, 10144},
    {22, 10123}, {18, 10132}, {11, 10117}, {27, 14939}, {58, 23955}, {49, 10151}, {21, 10138},
    {44, 23953}, {29, 10124}, {45, 10147}, {43, 10146}, {30, 10125}, {48, 10150}, {32, 10101},
    {17, 23952}, {52, 10154}, {37, 10142}, {28, 10106}, {23, 10109}, {26, 10100}, {31, 10126},
    {34, 10139}, {38, 10143}
};
const cFEOptionChoice cFEOptionRows::sThrowsChoices[] = {{0, 11057}, {1, 11056}};

#define NUM_CHOICES(choices) (sizeof(choices) / sizeof(choices[0]))

// Created on first use.
cFEOptionRows* cFEOptionRows::Get() {
    if (!sRows)
        sRows = new (0) cFEOptionRows;
    return sRows;
}

// The next use creates it again.
void cFEOptionRows::Destroy() {
    delete sRows;
    sRows = 0;
}

// Has made no rows yet.
cFEOptionRows::cFEOptionRows() {
    mUnkA8 = 0;
    mOption50 = 0;
    mOption51 = 0;
    mOption53 = 0;
    for (int i = 0; i < NUM_CACHED_OPTIONS; ++i)
        mRows[i] = 0;
}

// Every option has its kind of row, its line of text and its list. The caller owns the row.
cFEOptionRow* cFEOptionRows::Create(eFEOption option) {
    cMemHeap* heap = cFEManager::Get()->GetScreenHeap();
    int rumbleLabels[4] = {3117, 3118, 3119, 3120};

    switch (option) {
    case OPTION_INNINGS:
        mRows[OPTION_INNINGS] = new (heap) cFESettingTableRow(OPTION_INNINGS, 608,
            sInningsChoices, NUM_CHOICES(sInningsChoices));
        return mRows[OPTION_INNINGS];
    case OPTION_MODE:
        mRows[OPTION_MODE] = new (heap) cFEModeRow(OPTION_MODE, 3204, sModeChoices,
                                                   NUM_CHOICES(sModeChoices));
        return mRows[OPTION_MODE];
    case OPTION_02:
        mRows[OPTION_02] = new (heap) cFESettingTableRow(OPTION_02, 14554, sOption02Choices,
                                                         NUM_CHOICES(sOption02Choices));
        return mRows[OPTION_02];
    case OPTION_03:
        mRows[OPTION_03] = new (heap) cFEOption03Row(OPTION_03, 23755, sOption03Choices,
                                                     NUM_CHOICES(sOption03Choices));
        return mRows[OPTION_03];
    case OPTION_04:
        mRows[OPTION_04] = new (heap) cFESettingTableRow(OPTION_04, 14555, sOption04Choices,
                                                         NUM_CHOICES(sOption04Choices));
        return mRows[OPTION_04];
    case OPTION_05:
        mRows[OPTION_05] = new (heap) cFESettingTableRow(OPTION_05, 3101, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_05];
    case OPTION_06:
        mRows[OPTION_06] = new (heap) cFESettingTableRow(OPTION_06, 3112, sOption06Choices,
                                                         NUM_CHOICES(sOption06Choices));
        return mRows[OPTION_06];
    case OPTION_07:
        mRows[OPTION_07] = new (heap) cFESettingTableRow(OPTION_07, 3100, sOption07Choices,
                                                         NUM_CHOICES(sOption07Choices));
        return mRows[OPTION_07];
    case OPTION_08:
        mRows[OPTION_08] = new (heap) cFESettingTableRow(OPTION_08, 3103, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_08];
    case OPTION_09:
        mRows[OPTION_09] = new (heap) cFESettingTableRow(OPTION_09, 14451, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_09];
    case OPTION_0A:
        mRows[OPTION_0A] = new (heap) cFEOption0ARow(OPTION_0A, 14558, sOffOn, NUM_CHOICES(sOffOn));
        return mRows[OPTION_0A];
    case OPTION_0B:
        mRows[OPTION_0B] = new (heap) cFESettingTableRow(OPTION_0B, 14559, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_0B];
    case OPTION_0C:
        mRows[OPTION_0C] = new (heap) cFESettingTableRow(OPTION_0C, 9761, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_0C];
    case OPTION_0D:
        mRows[OPTION_0D] = new (heap) cFESettingTableRow(OPTION_0D, 14687, sOption0DChoices,
                                                         NUM_CHOICES(sOption0DChoices));
        return mRows[OPTION_0D];
    case OPTION_0E:
        mRows[OPTION_0E] = new (heap) cFESettingTableRow(OPTION_0E, 20317, sOption0EChoices,
                                                         NUM_CHOICES(sOption0EChoices));
        return mRows[OPTION_0E];
    case OPTION_0F:
        mRows[OPTION_0F] = new (heap) cFESettingTableRow(OPTION_0F, 22350, sOption0FChoices,
                                                         NUM_CHOICES(sOption0FChoices));
        return mRows[OPTION_0F];
    case OPTION_INJURIES:
        mRows[OPTION_INJURIES] = new (heap) cFESettingTableRow(OPTION_INJURIES, 611,
            sInjuriesChoices, NUM_CHOICES(sInjuriesChoices));
        return mRows[OPTION_INJURIES];
    case OPTION_SUSPENSIONS:
        mRows[OPTION_SUSPENSIONS] = new (heap) cFESettingTableRow(OPTION_SUSPENSIONS, 18590,
            sSuspensionsChoices, NUM_CHOICES(sSuspensionsChoices));
        return mRows[OPTION_SUSPENSIONS];
    case OPTION_FIELDING_ERRORS:
        mRows[OPTION_FIELDING_ERRORS] = new (heap) cFESettingTableRow(OPTION_FIELDING_ERRORS,
            3102, sOffOn, NUM_CHOICES(sOffOn));
        return mRows[OPTION_FIELDING_ERRORS];
    case OPTION_13:
        mRows[OPTION_13] = new (heap) cFESettingTableRow(OPTION_13, 3113, sOption13Choices,
                                                         NUM_CHOICES(sOption13Choices));
        return mRows[OPTION_13];
    case OPTION_14:
        mRows[OPTION_14] = new (heap) cFESettingTableRow(OPTION_14, 610, sOption14Choices,
                                                         NUM_CHOICES(sOption14Choices));
        return mRows[OPTION_14];
    case OPTION_15:
        mRows[OPTION_15] = new (heap) cFESettingTableRow(OPTION_15, 15502, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_15];
    case OPTION_16:
        mRows[OPTION_16] = new (heap) cFESettingTableRow(OPTION_16, 4080, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_16];
    case OPTION_17:
        mRows[OPTION_17] = new (heap) cFESettingTableRow(OPTION_17, 4050, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_17];
    case OPTION_18:
        mRows[OPTION_18] = new (heap) cFESettingTableRow(OPTION_18, 15503, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_18];
    case OPTION_19:
        mRows[OPTION_19] = new (heap) cFESettingTableRow(OPTION_19, 15503, sOption19Choices,
                                                         NUM_CHOICES(sOption19Choices));
        return mRows[OPTION_19];
    case OPTION_1A:
        mRows[OPTION_1A] = new (heap) cFESettingTableRow(OPTION_1A, 23061, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_1A];
    case OPTION_1B:
        mRows[OPTION_1B] = new (heap) cFESettingTableRow(OPTION_1B, 3104, sOption1BChoices,
                                                         NUM_CHOICES(sOption1BChoices));
        return mRows[OPTION_1B];
    case OPTION_1C:
        mRows[OPTION_1C] = new (heap) cFESettingTableRow(OPTION_1C, 3115, sOption13Choices,
                                                         NUM_CHOICES(sOption13Choices));
        return mRows[OPTION_1C];
    case OPTION_1D:
        mRows[OPTION_1D] = new (heap) cFESettingTableRow(OPTION_1D, 3116, sOption13Choices,
                                                         NUM_CHOICES(sOption13Choices));
        return mRows[OPTION_1D];
    case OPTION_1E:
        mRows[OPTION_1E] = new (heap) cFESettingTableRow(OPTION_1E, 20411, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_1E];
    case OPTION_1F:
        mRows[OPTION_1F] = new (heap) cFESettingTableRow(OPTION_1F, 22571, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_1F];
    case OPTION_RATING_BOOST:
        mRows[OPTION_RATING_BOOST] = new (heap) cFESettingTableRow(OPTION_RATING_BOOST, 20414,
                                                                   sOffOn, NUM_CHOICES(sOffOn));
        return mRows[OPTION_RATING_BOOST];
    case OPTION_21:
        mRows[OPTION_21] = new (heap) cFESettingTableRow(OPTION_21, 22700, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_21];
    case OPTION_22:
        mRows[OPTION_22] = new (heap) cFESettingTableRow(OPTION_22, 22701, sOption22Choices,
                                                         NUM_CHOICES(sOption22Choices));
        return mRows[OPTION_22];
    case OPTION_23:
        mRows[OPTION_23] = new (heap) cFESettingTableRow(OPTION_23, 23720, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_23];
    case OPTION_24:
        mRows[OPTION_24] = new (heap) cFESettingTableRow(OPTION_24, 3114, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_24];
    case OPTION_25:
        mRows[OPTION_25] = new (heap) cFESettingTableRow(OPTION_25, 3113, sOption13Choices,
                                                         NUM_CHOICES(sOption13Choices));
        return mRows[OPTION_25];
    case OPTION_26:
        mRows[OPTION_26] = new (heap) cFESettingTableRow(OPTION_26, 23670, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_26];
    case OPTION_27:
        mRows[OPTION_27] = new (heap) cFESettingTableRow(OPTION_27, 23800, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_27];
    case OPTION_28:
        mRows[OPTION_28] = new (heap) cFESettingTableRow(OPTION_28, 23815, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_28];
    case OPTION_29:
        mRows[OPTION_29] = new (heap) cFESettingTableRow(OPTION_29, 24012, sOffOn,
                                                         NUM_CHOICES(sOffOn));
        return mRows[OPTION_29];
    case OPTION_DIFFICULTY:
        return new (heap) cFEDifficultyRow(OPTION_DIFFICULTY, 3316, sDifficultyChoices,
                                           NUM_CHOICES(sDifficultyChoices));
    case OPTION_SEASON_LENGTH:
        return new (heap) cFESeasonLengthRow(OPTION_SEASON_LENGTH, 4040, sSeasonLengthChoices,
                                             NUM_CHOICES(sSeasonLengthChoices));
    case OPTION_RUMBLE_1:
        return new (heap) cFESettingTableRow(OPTION_RUMBLE_1, rumbleLabels[0], sOffOn,
                                             NUM_CHOICES(sOffOn));
    case OPTION_RUMBLE_2:
        return new (heap) cFESettingTableRow(OPTION_RUMBLE_2, rumbleLabels[1], sOffOn,
                                             NUM_CHOICES(sOffOn));
    case OPTION_RUMBLE_3:
        return new (heap) cFESettingTableRow(OPTION_RUMBLE_3, rumbleLabels[2], sOffOn,
                                             NUM_CHOICES(sOffOn));
    case OPTION_RUMBLE_4:
        return new (heap) cFESettingTableRow(OPTION_RUMBLE_4, rumbleLabels[3], sOffOn,
                                             NUM_CHOICES(sOffOn));
    case OPTION_2F:
        return new (heap) cFESettingTableRow(OPTION_2F, 13186, sOption2FChoices,
                                             NUM_CHOICES(sOption2FChoices));
    case OPTION_30:
        return new (heap) cFESettingTableRow(OPTION_30, 13185, sOption30Choices,
                                             NUM_CHOICES(sOption30Choices));
    case OPTION_31:
        return new (heap) cFESettingTableRow(OPTION_31, 11066, sOption31Choices,
                                             NUM_CHOICES(sOption31Choices));
    case OPTION_32:
        return new (heap) cFESettingTableRow(OPTION_32, 14643, sOffOn, NUM_CHOICES(sOffOn));
    case OPTION_33:
        return new (heap) cFESettingTableRow(OPTION_33, 14644, sOption33Choices,
                                             NUM_CHOICES(sOption33Choices));
    case OPTION_34:
        return new (heap) cFESettingTableRow(OPTION_34, 14645, sOption34Choices,
                                             NUM_CHOICES(sOption34Choices));
    case OPTION_SCENARIO_INNING:
        return new (heap) cFENumberRow(OPTION_SCENARIO_INNING, 1352, 1, 30, 1);
    case OPTION_SCENARIO_HALF:
        return new (heap) cFEHalfInningRow(OPTION_SCENARIO_HALF, 1353, sHalfInningChoices,
                                           NUM_CHOICES(sHalfInningChoices));
    case OPTION_SCENARIO_OUTS:
        return new (heap) cFENumberRow(OPTION_SCENARIO_OUTS, 1356, 0, 2, 1);
    case OPTION_SCENARIO_STRIKES:
        return new (heap) cFENumberRow(OPTION_SCENARIO_STRIKES, 1357, 0, 2, 1);
    case OPTION_SCENARIO_BALLS:
        return new (heap) cFENumberRow(OPTION_SCENARIO_BALLS, 1358, 0, 3, 1);
    case OPTION_SCENARIO_RUNS_1:
        return new (heap) cFENumberRow(OPTION_SCENARIO_RUNS_1, 1359, 0, 30, 1);
    case OPTION_SCENARIO_RUNS_2:
        return new (heap) cFENumberRow(OPTION_SCENARIO_RUNS_2, 1360, 0, 30, 1);
    case OPTION_SCENARIO_PITCHER_1:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_PITCHER_1, 1361, 0);
    case OPTION_SCENARIO_PITCHER_2:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_PITCHER_2, 1368, 1);
    case OPTION_SCENARIO_STAMINA_1:
        return new (heap) cFEPercentRow(OPTION_SCENARIO_STAMINA_1, 1362, 0, 100, 1);
    case OPTION_SCENARIO_STAMINA_2:
        return new (heap) cFEPercentRow(OPTION_SCENARIO_STAMINA_2, 1369, 0, 100, 1);
    case OPTION_SCENARIO_BATTER:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_BATTER, 1363, 2);
    case OPTION_SCENARIO_OTHER_BATTER:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_OTHER_BATTER, 1370, 3);
    case OPTION_SCENARIO_RUNNER_1:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_RUNNER_1, 1364, 4);
    case OPTION_SCENARIO_RUNNER_2:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_RUNNER_2, 1365, 5);
    case OPTION_SCENARIO_RUNNER_3:
        return new (heap) cFEPlayerRow(OPTION_SCENARIO_RUNNER_3, 1366, 6);
    case OPTION_PITCHER_DELIVERY:
        return new (heap) cFEDeliveryRow(OPTION_PITCHER_DELIVERY, 9726, sDeliveryChoices,
                                         NUM_CHOICES(sDeliveryChoices));
    case OPTION_PITCHER_THROWS:
        return new (heap) cFEThrowsRow(OPTION_PITCHER_THROWS, 6211, sThrowsChoices,
                                       NUM_CHOICES(sThrowsChoices));
    case OPTION_4D:
        return new (heap) cFEOption4DRow(OPTION_4D, 4100, sNoYes, NUM_CHOICES(sNoYes));
    case OPTION_53:
        mOption53 = new (heap) cFEOption53Row(OPTION_53, 18143, sNoYes, NUM_CHOICES(sNoYes));
        return mOption53;
    case OPTION_4E:
        return new (heap) cFEOption4ERow(OPTION_4E, 15500, sOffOn, NUM_CHOICES(sOffOn));
    case OPTION_4F:
        return new (heap) cFEOption4FRow(OPTION_4F, 23654, sOffOn, NUM_CHOICES(sOffOn));
    case OPTION_50:
        mOption50 = new (heap) cFEOption50Row(false, OPTION_50, 15501, sOption50Choices,
                                              NUM_CHOICES(sOption50Choices));
        return mOption50;
    case OPTION_51:
        mOption51 = new (heap) cFEOption50Row(true, OPTION_50, 15520, sOption50Choices,
                                              NUM_CHOICES(sOption50Choices));
        return mOption51;
    case OPTION_USER_PROFILE:
        return new (heap) cFEUserProfileRow(OPTION_USER_PROFILE);
    case OPTION_VOLUME_0:
        return new (heap) cFEVolumeRow(OPTION_VOLUME_0, 9240, sVolumeChoices,
                                       NUM_CHOICES(sVolumeChoices));
    case OPTION_VOLUME_3:
        return new (heap) cFEVolumeRow(OPTION_VOLUME_3, 3900, sVolumeChoices,
                                       NUM_CHOICES(sVolumeChoices));
    case OPTION_VOLUME_1:
        return new (heap) cFEVolumeRow(OPTION_VOLUME_1, 9241, sVolumeChoices,
                                       NUM_CHOICES(sVolumeChoices));
    case OPTION_VOLUME_4:
        return new (heap) cFEVolumeRow(OPTION_VOLUME_4, 9244, sVolumeChoices,
                                       NUM_CHOICES(sVolumeChoices));
    case OPTION_VOLUME_2:
        return new (heap) cFEVolumeRow(OPTION_VOLUME_2, 3920, sVolumeChoices,
                                       NUM_CHOICES(sVolumeChoices));
    case OPTION_TUNING_0:
    case OPTION_TUNING_1:
    case OPTION_TUNING_2:
    case OPTION_TUNING_3:
    case OPTION_TUNING_4:
    case OPTION_TUNING_5:
    case OPTION_TUNING_6:
    case OPTION_TUNING_7:
    case OPTION_TUNING_8:
    case OPTION_TUNING_9:
    case OPTION_TUNING_10:
    case OPTION_TUNING_11:
    case OPTION_TUNING_12:
    case OPTION_TUNING_13:
    case OPTION_TUNING_14:
    case OPTION_TUNING_15:
    case OPTION_TUNING_16:
    case OPTION_TUNING_17:
    case OPTION_TUNING_18:
    case OPTION_TUNING_19:
    case OPTION_TUNING_20:
    case OPTION_TUNING_21:
    case OPTION_TUNING_22:
    case OPTION_TUNING_23:
    case OPTION_TUNING_24:
    case OPTION_TUNING_25:
    case OPTION_TUNING_26:
    case OPTION_TUNING_27:
    case OPTION_TUNING_28:
    case OPTION_TUNING_29:
    case OPTION_TUNING_30:
    case OPTION_TUNING_31:
    case OPTION_TUNING_32:
    case OPTION_TUNING_33:
    case OPTION_TUNING_34:
    case OPTION_TUNING_35:
    case OPTION_TUNING_36:
    case OPTION_TUNING_37:
    case OPTION_TUNING_38:
    case OPTION_TUNING_39:
    case OPTION_TUNING_40:
    case OPTION_TUNING_41:
    case OPTION_TUNING_42:
    case OPTION_TUNING_43:
    case OPTION_TUNING_44:
    case OPTION_TUNING_45: {
        int number = option - OPTION_TUNING_0;
        return new (heap) cFETuningRow(option, sTuningLabels[number], 0, 100, 1);
    }
    }
    return 0;
}

// Only the remembered ones can be found.
cFEOptionRow* cFEOptionRows::Find(eFEOption option) {
    if ((unsigned int)option < NUM_CACHED_OPTIONS)
        return mRows[option];
    if (option == OPTION_50)
        return mOption50;
    if (option == OPTION_51)
        return mOption51;
    if (option == OPTION_53)
        return mOption53;
    return 0;
}

// Forgets the rows when their menu is gone; two of them stay.
void cFEOptionRows::Clear() {
    for (int i = 0; i < NUM_CACHED_OPTIONS; ++i)
        mRows[i] = 0;
    mUnkA8 = 0;
    mOption50 = 0;
}
