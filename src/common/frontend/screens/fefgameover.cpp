#include "common/frontend/screens/fefgameover.h"

#include "common/database/gamesettings.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Ends the season of the franchise and gets the clubs ready for the next one.
extern "C" void fn_800A2030(cSeason* season, int);

// Has no state of its own.
cFEFGameOver::cFEFGameOver(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFGameOver::Init() {
    cFEMenuScreen::Init();
}

// The navigation bar offers only the accept button.
void cFEFGameOver::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
}

// Has nothing of its own to do each frame.
void cFEFGameOver::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFGameOver::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFGameOver::OnExited() {}

// Nothing to do.
void cFEFGameOver::Unk238() {}

// Nothing to do.
void cFEFGameOver::Unk240() {}

// The accept button: ends the season of the franchise and goes on.
bool cFEFGameOver::OnAccept(int pad) {
    fn_800A2030(cSeason::Get(), 1);
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Always false, as for any screen.
bool cFEFGameOver::Unk248(int value) {
    return false;
}

// The next screen is always ADVANCE.
void cFEFGameOver::GetNextScreen(char* name) {
    strncpy(name, "ADVANCE", 16);
}
