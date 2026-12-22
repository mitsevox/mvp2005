#include "common/frontend/screens/fegameplayoptions.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"

// Sets the options that go with the easier of the two sides' difficulties.

// The rows from top to bottom.
static eFEOption sGameplayOptions[] = {
    OPTION_INNINGS, OPTION_MODE, OPTION_02, OPTION_04, OPTION_05, OPTION_06, OPTION_23, OPTION_24,
    OPTION_26, OPTION_27, OPTION_07, OPTION_08, OPTION_09, OPTION_0A, OPTION_0B, OPTION_0C,
    OPTION_0D, OPTION_0E, OPTION_0F, OPTION_INJURIES, OPTION_FIELDING_ERRORS, OPTION_14, OPTION_1B,
    OPTION_25, OPTION_28, OPTION_29, OPTION_RUMBLE_1, OPTION_RUMBLE_2, OPTION_RUMBLE_3,
    OPTION_RUMBLE_4
};

// Asks before changes are lost.
cFEGameplayOptions::cFEGameplayOptions(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEUnkSmartOptions(name, visible, enabled, x, y, width, height, layer, true, 13156,
                         NUM_OPTIONS(sGameplayOptions), sGameplayOptions),
      cFECardAccess(false) {}

// Until the player has kept options of their own, they follow the difficulty.
void cFEGameplayOptions::OnEnter() {
    cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        if (!AreOptionsKept()) {
            cGameSettings* saved = lbl_8061930C->GetSavedGameOptions();
            saved->mDifficulty[1] = settings->mDifficulty[1];
            saved->mDifficulty[0] = settings->mDifficulty[0];
            SetDifficultyOptions(saved);
        }
    } else if (!AreOptionsKept()
               && cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_UPDATE_BACKEND) {
        SetDifficultyOptions(settings);
    }
    cFEUnkSmartOptions::OnEnter();
    SetTitle(13200);
    mCheckRows = true;
    UpdateRumbleRows();
    if (cFESettings::Get()->IsExhibition())
        SetPlayersOnly(true);
}

// Remembers that the player has chosen the options, if they were saved.
bool cFEGameplayOptions::OnAccept(int pad) {
    bool used = cFEUnkSmartOptions::OnAccept(pad);
    if (IsPadAllowed(pad)
        && cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT)
        SetOptionsKept(true);
    return used;
}

// A controller can be pulled out at any time.
void cFEGameplayOptions::Update() {
    cFEUnkSmartOptions::Update();
    UpdateRumbleRows();
}
