#include "common/frontend/screens/fehrdoptions.h"

#include "common/database/gamesettings.h"

// The rows from top to bottom.
static eFEOption sHrdOptions[] = {OPTION_31};

// Lets the player leave without a question.
cFEHrdOptions::cFEHrdOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sHrdOptions), sHrdOptions) {}

// Listens to the controllers that play the game only.
void cFEHrdOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(14647);
    SetPlayersOnly(true);
}

// Goes on with the choice that was made.
bool cFEHrdOptions::OnAccept(int pad) {
    if (IsPadAllowed(pad) == true)
        MarkEntered();
    return cFESmartOptions::OnAccept(pad);
}

// Gets both games of the showdown ready to be played.
void cFEHrdOptions::OnExited() {
    lbl_806192E0->mGames[0]->OnStartOfGame();
    lbl_806192E0->mGames[1]->OnStartOfGame();
}
