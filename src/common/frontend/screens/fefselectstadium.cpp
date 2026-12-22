#include "common/frontend/screens/fefselectstadium.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feutil.h"

#include <string.h>

// Has no state of its own.
cFEFSelectStadium::cFEFSelectStadium(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Forgets what was picked the last time.
void cFEFSelectStadium::Init() {
    cFEMenuScreen::Init();
    ClearSeasonEndsShown();
}

// The navigation bar offers the back button and the accept button.
void cFEFSelectStadium::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    mGrid = Get("GRID", true)->AsGridGroup();
}

// Has nothing of its own to put away.
void cFEFSelectStadium::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSelectStadium::OnExited() {}

// Leaves the screen the way it was entered.
bool cFEFSelectStadium::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Goes on to the next screen.
bool cFEFSelectStadium::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves left in the list of stadiums.
bool cFEFSelectStadium::OnLeft(int pad) {
    mGrid->OnLeft();
    return true;
}

// Left was let go: the list of stadiums stops scrolling.
bool cFEFSelectStadium::OnLeftReleased(int pad) {
    mGrid->OnLeftReleased();
    return true;
}

// Moves right in the list of stadiums.
bool cFEFSelectStadium::OnRight(int pad) {
    mGrid->OnRight();
    return true;
}

// Right was let go: the list of stadiums stops scrolling.
bool cFEFSelectStadium::OnRightReleased(int pad) {
    mGrid->OnRightReleased();
    return true;
}

// Moves up in the list of stadiums.
bool cFEFSelectStadium::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of stadiums stops scrolling.
bool cFEFSelectStadium::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}

// Moves down in the list of stadiums.
bool cFEFSelectStadium::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of stadiums stops scrolling.
bool cFEFSelectStadium::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// A pick in the list of stadiums goes on to the next screen.
bool cFEFSelectStadium::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mGrid) {
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    }
    return false;
}

// Every row's button is named after the screen it opens.
void cFEFSelectStadium::GetNextScreen(char* name) {
    strncpy(name, mGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}
