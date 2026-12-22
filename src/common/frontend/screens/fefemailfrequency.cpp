#include "common/frontend/screens/fefemailfrequency.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Starts with nothing looked up or chosen.
cFEFEmailFrequency::cFEFEmailFrequency(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mUnk138 = 0;
}

// Finds the list of kinds in the layout.
void cFEFEmailFrequency::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
}

// Offers the way back and the button that changes how often a message is sent, and fills the list.
void cFEFEmailFrequency::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->Add(0, 6666, 2);
    UpdateList();
}

// Remembers that something was changed.
void cFEFEmailFrequency::OnSpin(cFESpinGroup* spin, bool next) {
    mUnk138 = 1;
}

// Up was let go: the list of kinds stops scrolling.
bool cFEFEmailFrequency::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Down was let go: the list of kinds stops scrolling.
bool cFEFEmailFrequency::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}
