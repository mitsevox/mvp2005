#include "common/frontend/screens/fefranchiseoptions.h"

// The rows from top to bottom.
static eFEOption sFranchiseOptions[] = {
    OPTION_DIFFICULTY, OPTION_MODE, OPTION_02, OPTION_04, OPTION_05, OPTION_06, OPTION_07,
    OPTION_23, OPTION_24, OPTION_26, OPTION_27, OPTION_08, OPTION_09, OPTION_0A, OPTION_0B,
    OPTION_0C, OPTION_0D, OPTION_0E, OPTION_0F, OPTION_INJURIES, OPTION_SUSPENSIONS,
    OPTION_FIELDING_ERRORS, OPTION_14, OPTION_1B, OPTION_25, OPTION_RUMBLE_1, OPTION_RUMBLE_2,
    OPTION_RUMBLE_3, OPTION_RUMBLE_4, OPTION_15, OPTION_16, OPTION_17, OPTION_18, OPTION_1E,
    OPTION_1F, OPTION_RATING_BOOST, OPTION_28, OPTION_29
};

// Asks before changes are lost.
cFEFranchiseOptions::cFEFranchiseOptions(const char* name, bool visible, bool enabled, int x, int y,
                                         int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, true, 13156,
                      NUM_OPTIONS(sFranchiseOptions), sFranchiseOptions) {}

// The rumble rows are only for the controllers they belong to.
void cFEFranchiseOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(3099);
    mCheckRows = true;
    UpdateRumbleRows();
}

// A controller can be pulled out at any time.
void cFEFranchiseOptions::Update() {
    cFESmartOptions::Update();
    UpdateRumbleRows();
}

// Remembers that the player has chosen the options.
bool cFEFranchiseOptions::OnAccept(int pad) {
    bool used = cFESmartOptions::OnAccept(pad);
    SetOptionsKept(true);
    return used;
}
