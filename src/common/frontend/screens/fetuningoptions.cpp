#include "common/frontend/screens/fetuningoptions.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fespingroup.h"

// The rows from top to bottom: every number that has a row.
static eFEOption sTuningOptions[] = {
    OPTION_TUNING_0, OPTION_TUNING_1, OPTION_TUNING_2, OPTION_TUNING_3, OPTION_TUNING_4,
    OPTION_TUNING_5, OPTION_TUNING_6, OPTION_TUNING_7, OPTION_TUNING_8, OPTION_TUNING_9,
    OPTION_TUNING_10, OPTION_TUNING_11, OPTION_TUNING_12, OPTION_TUNING_13, OPTION_TUNING_14,
    OPTION_TUNING_15, OPTION_TUNING_16, OPTION_TUNING_17, OPTION_TUNING_18, OPTION_TUNING_19,
    OPTION_TUNING_20, OPTION_TUNING_21, OPTION_TUNING_22, OPTION_TUNING_23, OPTION_TUNING_24,
    OPTION_TUNING_25, OPTION_TUNING_26, OPTION_TUNING_27, OPTION_TUNING_28, OPTION_TUNING_29,
    OPTION_TUNING_30, OPTION_TUNING_31, OPTION_TUNING_32, OPTION_TUNING_33, OPTION_TUNING_34,
    OPTION_TUNING_35, OPTION_TUNING_36, OPTION_TUNING_37, OPTION_TUNING_38, OPTION_TUNING_39,
    OPTION_TUNING_40, OPTION_TUNING_41, OPTION_TUNING_42, OPTION_TUNING_43, OPTION_TUNING_44,
    OPTION_TUNING_45
};

// The 29 options after those. They have no row, and nothing reads the list.
static int sOptionsWithoutRow[] = {
    130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144,
    145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158
};

// Asks before changes are lost.
cFETuningOptions::cFETuningOptions(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEUnkSmartOptions(name, visible, enabled, x, y, width, height, layer, true, 13156,
                         NUM_OPTIONS(sTuningOptions), sTuningOptions),
      cFECardAccess(false) {}

// Starts with the numbers that are saved, at the second difficulty.
void cFETuningOptions::OnEnter() {
    cFEUnkSmartOptions::OnEnter();
    SetTitle(1399);
    CopyNumbers(LOAD_NUMBERS);
    cFEOptionRow::sSettings->SetTuningDifficulty(1);
    LoadRows();
    Get("DIFFTEXT", true)->AsTextList()->SetIndex(1);
    ShowDifficulty();
}

// Tells the saved settings, which do nothing about it.
void cFETuningOptions::OnExit() {
    lbl_8061930C->GetSavedGameOptions()->Unk80087B10();
}

// Saves the numbers of all difficulties.
bool cFETuningOptions::OnAccept(int pad) {
    lbl_8061930C->GetSavedGameOptions()->SetTuningDifficulty(
        cFEOptionRow::sSettings->mTuningDifficulty);
    bool used = cFEUnkSmartOptions::OnAccept(pad);
    CopyNumbers(SAVE_NUMBERS);
    return used;
}

// Turns to the difficulty before.
bool cFETuningOptions::OnPrevious(int pad) {
    Get("DIFFICULTY", true)->AsSpinGroup()->OnPrevious(true);
    ShowDifficulty();
    return true;
}

// The button was let go: the difficulty stops turning back.
bool cFETuningOptions::OnPreviousReleased(int pad) {
    Get("DIFFICULTY", true)->AsSpinGroup()->OnPreviousReleased();
    ShowDifficulty();
    return true;
}

// Turns to the next difficulty.
bool cFETuningOptions::OnNext(int pad) {
    Get("DIFFICULTY", true)->AsSpinGroup()->OnNext(true);
    ShowDifficulty();
    return true;
}

// The button was let go: the difficulty stops moving on.
bool cFETuningOptions::OnNextReleased(int pad) {
    Get("DIFFICULTY", true)->AsSpinGroup()->OnNextReleased();
    ShowDifficulty();
    return true;
}

// Both settings have to be at the same difficulty for each copy.
void cFETuningOptions::CopyNumbers(eCopy direction) {
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        cGameSettings* saved = lbl_8061930C->GetSavedGameOptions();
        cGameSettings* settings = cFEOptionRow::sSettings;
        saved->SetTuningDifficulty(difficulty);
        settings->SetTuningDifficulty(difficulty);
        switch (direction) {
        case SAVE_NUMBERS:
            LoadRows();
            StoreSavedRows();
            break;
        case LOAD_NUMBERS:
            LoadSavedRows();
            StoreRows();
            break;
        }
    }
}

// The rows are filled again with the numbers of the other difficulty.
void cFETuningOptions::ShowDifficulty() {
    StoreRows();
    cGameSettings* settings = cFEOptionRow::sSettings;
    settings->SetTuningDifficulty(Get("DIFFTEXT", true)->AsTextList()->GetIndex());
    LoadRows();
    RefreshRows();
}

// The choice between the arrows is the difficulty, or the number of a row.
void cFETuningOptions::OnSpin(cFESpinGroup* spin, bool next) {
    cFEUnkSmartOptions::OnSpin(spin, next);
    ShowDifficulty();
}
