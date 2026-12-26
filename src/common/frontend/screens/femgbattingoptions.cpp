#include "common/frontend/screens/femgbattingoptions.h"

#include "common/database/gamesettings.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"

// The rows from top to bottom.
static eFEOption sBattingOptions[] = {
    OPTION_PITCHER_DELIVERY, OPTION_PITCHER_THROWS, OPTION_23,      OPTION_RUMBLE_1,
    OPTION_RUMBLE_2,         OPTION_RUMBLE_3,       OPTION_RUMBLE_4};

// Lets the player leave without a question.
cFEMGBattingOptions::cFEMGBattingOptions(const char* name, bool visible, bool enabled, int x, int y,
                                         int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sBattingOptions), sBattingOptions) {}

// In a franchise the hand of the pitcher is given and cannot be changed.
void cFEMGBattingOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(271);
    mCheckRows = true;
    UpdateRumbleRows();
    SetPlayersOnly(true);
    if (cFESettings::Get()->IsFranchise()) {
        cFEOptionRow* row = FindRow(OPTION_PITCHER_THROWS);
        row->SelectValue(cFESettings::Get()->mData.mPitcherHand);
        row->GetGroup()->SetEnabled(false);
    }
}

// Gets the game ready to be played.
void cFEMGBattingOptions::OnExited() {
    gGameStore->mGames[0]->OnStartOfGame();
}

// Keeps the choices, in the user's data as well when the screen was opened that way, and goes on.
bool cFEMGBattingOptions::OnAccept(int pad) {
    if (IsPadAllowed(pad) == true) {
        StoreRows();
        if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT))
            StoreSavedRows();
        MarkEntered();
        cFEScreenName name;
        if (cFESettings::Get()->IsFranchise() == true)
            name = "ADVANCE_OWNER";
        else
            name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        return true;
    }
    return false;
}

// A controller can be plugged in or pulled out at any time.
void cFEMGBattingOptions::Update() {
    cFESmartOptions::Update();
    UpdateRumbleRows();
}
