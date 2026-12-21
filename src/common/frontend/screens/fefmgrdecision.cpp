#include "common/frontend/screens/fefmgrdecision.h"

#include "common/frontend/fegridgroup.h"

#include <string.h>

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
