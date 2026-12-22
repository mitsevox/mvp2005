#include "common/frontend/screens/feplayerstats.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEPlayerStats::cFEPlayerStats(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk1DC = 0;
    mUnk1E0 = -1;
    mUnk1E4 = 0;
}

// Looks up the bar with the player's details.
void cFEPlayerStats::Init() {
    cFEMenuScreen::Init();
    mUnk154 = cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Has nothing of its own to put away.
void cFEPlayerStats::OnExit() {
    cFEMenuScreen::OnExit();
}

// Moves up in the list of players.
bool cFEPlayerStats::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEPlayerStats::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEPlayerStats::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEPlayerStats::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Turns the team back.
bool cFEPlayerStats::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFEPlayerStats::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFEPlayerStats::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFEPlayerStats::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Turns the league back.
bool cFEPlayerStats::OnPrevious2(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEPlayerStats::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEPlayerStats::OnNext2(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEPlayerStats::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}
