#include "common/frontend/screens/fecsart.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Has no state of its own.
cFECsArt::cFECsArt(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// The navigation bar offers only the back button.
void cFECsArt::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
}

// The only command leaves the screen.
void cFECsArt::OnNavBar(int command, int pad) {
    if (!command) {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
