#include "common/frontend/screens/fetestscreen.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Has no state of its own.
cFETestScreen::cFETestScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// The navigation bar offers the back button.
void cFETestScreen::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
}

// The first command leaves the screen.
void cFETestScreen::OnNavBar(int command, int pad) {
    cFEScreenName name;
    if (!command) {
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
