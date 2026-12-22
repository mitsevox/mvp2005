#include "common/frontend/screens/fefmgrdecision.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fenotifiedsimprog.h"

#include <string.h>

// Opens the screen that plays the days, for the day that is on.
void cFEFMgrDecision::Unk8046D9E8() {
    mSimulation->Unk80470710(0);
}

// The day changed: writes the new date.
void cFEFMgrDecision::OnDayChanged(int day) {
    UpdateDates();
}

// Has nothing of its own to do each frame.
void cFEFMgrDecision::Update() {
    cFEMenuScreen::Update();
}

// Moves down in the menu.
bool cFEFMgrDecision::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFMgrDecision::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFMgrDecision::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFMgrDecision::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// Asks before the franchise is left.
bool cFEFMgrDecision::OnBack(int pad) {
    AskToQuit();
    return true;
}

// Has the days up to the next game of the user simulated.
void cFEFMgrDecision::Unk8046F048() {
    mSimulation->Unk804704EC(0, 1, 2, -1);
}

// Has one day simulated.
void cFEFMgrDecision::Unk8046F07C() {
    mSimulation->Unk80470558(0, 1, 1, -1);
}

// Picks the screen to go on to; 0 keeps the one picked before.
void cFEFMgrDecision::SetNextScreen(const char* name) {
    if (name)
        strncpy(mNextScreen, name, sizeof(mNextScreen));
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFMgrDecision::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mFranchiseGrid->SetHighlighted(enabled);
}

// Offers the user profile on the navigation bar.
void cFEFMgrDecision::Unk290() {
    AddProfileButton((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"), 0);
}
