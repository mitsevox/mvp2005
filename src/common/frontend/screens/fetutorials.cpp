#include "common/frontend/screens/fetutorials.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Empties the cache of loaded archives.
extern "C" void fn_800E2BAC();

// Has no state of its own.
cFETutorials::cFETutorials(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// The navigation bar offers the back button and the accept button.
void cFETutorials::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
}

// Moves up in the menu.
bool cFETutorials::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFETutorials::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFETutorials::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFETutorials::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Opens the tutorial that is selected, once the loaded archives are dropped.
bool cFETutorials::OnAccept(int pad) {
    fn_800E2BAC();
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the screen the way it was entered.
bool cFETutorials::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFETutorials::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Every row's button is named after the screen it opens.
void cFETutorials::GetNextScreen(char* name) {
    strncpy(name,
            Get("CELL", true)
                ->AsGridGroup()
                ->GetSelectedCell()
                ->GetType(FEELEMENT_TEXT_BUTTON, true)
                ->mName,
            16);
}
