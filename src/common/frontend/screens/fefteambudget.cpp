#include "common/frontend/screens/fefteambudget.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fespingroup.h"

// Has no state of its own.
cFEFTeamBudget::cFEFTeamBudget(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to put away.
void cFEFTeamBudget::OnExit() {
    cFEMenuScreen::OnExit();
}

// Moves up in the list of players.
bool cFEFTeamBudget::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFTeamBudget::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The selection in the list of players is lit only while the screen has the controller.
void cFEFTeamBudget::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Moves left in the list of players.
bool cFEFTeamBudget::OnLeft(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnLeftReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the list of players.
bool cFEFTeamBudget::OnRight(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnRightReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Turns the league back.
bool cFEFTeamBudget::OnPrevious(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEFTeamBudget::OnPreviousReleased(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEFTeamBudget::OnNext(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEFTeamBudget::OnNextReleased(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}
