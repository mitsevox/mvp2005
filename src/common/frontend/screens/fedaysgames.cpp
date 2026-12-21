#include "common/frontend/screens/fedaysgames.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFEDaysGames::cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk17C = 0;
    mUnk180 = 0;
    mUnk184 = 0;
    mGameGrid = 0;
    mUnk18C = 0;
    mUnk190 = 0;
    mUnk198 = 4;
}

// Finds the list of games in the layout.
void cFEDaysGames::Init() {
    mGameGrid = Get("GAMEGRID", true)->AsGridGroup();
    cFEMenuScreen::Init();
}

// The bar at the top follows this screen. The selected game is lit only while the screen has the
// controller.
void cFEDaysGames::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    cFEManager::Get()->GetScreen("FTOPBAR")->SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
}

// Moves up in the list of games.
bool cFEDaysGames::OnUp(int pad) {
    mGameGrid->OnUp();
    return true;
}

// Up was let go: the list of games stops scrolling.
bool cFEDaysGames::OnUpReleased(int pad) {
    mGameGrid->OnUpReleased();
    return true;
}

// Moves down in the list of games.
bool cFEDaysGames::OnDown(int pad) {
    mGameGrid->OnDown();
    return true;
}

// Down was let go: the list of games stops scrolling.
bool cFEDaysGames::OnDownReleased(int pad) {
    mGameGrid->OnDownReleased();
    return true;
}
