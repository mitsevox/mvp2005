#include "common/frontend/screens/fefbankrupt.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Has no state of its own.
cFEFBankrupt::cFEFBankrupt(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFBankrupt::Init() {
    cFEMenuScreen::Init();
}

// The navigation bar offers only the accept button.
void cFEFBankrupt::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
}

// Has nothing of its own to do each frame.
void cFEFBankrupt::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFBankrupt::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFBankrupt::OnExited() {}

// Nothing to do.
void cFEFBankrupt::OnBeginFrame() {}

// Nothing to do.
void cFEFBankrupt::OnEndFrame() {}

// Goes on to the next screen.
bool cFEFBankrupt::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Always false, as for any screen.
bool cFEFBankrupt::OnClick(cFEElement* element) {
    return false;
}

// The next screen is always ADVANCE.
void cFEFBankrupt::GetNextScreen(char* name) {
    strncpy(name, "ADVANCE", 16);
}
