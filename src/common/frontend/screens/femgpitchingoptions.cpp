#include "common/frontend/screens/femgpitchingoptions.h"

#include "common/database/gamesettings.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"

// The rows from top to bottom.
static eFEOption sPitchingOptions[] = {OPTION_22,       OPTION_03,       OPTION_07,
                                       OPTION_RUMBLE_1, OPTION_RUMBLE_2, OPTION_RUMBLE_3,
                                       OPTION_RUMBLE_4};

// Lets the player leave without a question.
cFEMGPitchingOptions::cFEMGPitchingOptions(const char* name, bool visible, bool enabled, int x,
                                           int y, int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sPitchingOptions), sPitchingOptions) {}

// Listens to the controllers that play the game only.
void cFEMGPitchingOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(271);
    mCheckRows = true;
    UpdateRumbleRows();
    SetPlayersOnly(true);
}

// Gets the game ready to be played.
void cFEMGPitchingOptions::OnExited() {
    lbl_806192E0->mGames[0]->OnStartOfGame();
}

// Keeps the choices, in the user's data as well when the screen was opened that way, and goes on.
bool cFEMGPitchingOptions::OnAccept(int pad) {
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
void cFEMGPitchingOptions::Update() {
    cFESmartOptions::Update();
    UpdateRumbleRows();
}
