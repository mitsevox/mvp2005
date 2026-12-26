#include "common/frontend/screens/fefsplash.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Has no state of its own.
cFEFSplash::cFEFSplash(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFSplash::Init() {
    cFEMenuScreen::Init();
}

// The navigation bar offers the back button and the accept button.
void cFEFSplash::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(1, 6668);
    navBar->Add(0, 6669);
}

// Has nothing of its own to do each frame.
void cFEFSplash::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFSplash::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSplash::OnExited() {}

// Nothing to do.
void cFEFSplash::OnBeginFrame() {}

// Nothing to do.
void cFEFSplash::OnEndFrame() {}

// Goes on to the next screen.
bool cFEFSplash::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the next screen.
bool cFEFSplash::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Always false, as for any screen.
bool cFEFSplash::OnClick(cFEElement* element) {
    return false;
}

// There is no fixed next screen.
void cFEFSplash::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}
