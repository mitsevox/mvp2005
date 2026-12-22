#include "common/frontend/screens/feeasportsextras.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Empties the cache of loaded archives.
extern "C" void fn_800E2BAC(void);

// Drops the pictures of the menus, then empties the cache of loaded archives.
extern "C" void fn_800E2C08(void);

// Starts with nothing looked up or chosen.
cFEEaSportsExtras::cFEEaSportsExtras(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGoingBack = false;
}

// The navigation bar offers the back button and the accept button.
void cFEEaSportsExtras::OnEnter() {
    cFEMenuScreen::OnEnter();
    mGoingBack = false;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
}

// Moves up in the menu.
bool cFEEaSportsExtras::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEEaSportsExtras::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEEaSportsExtras::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEEaSportsExtras::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Opens the selected screen. For the credits and the page of the advertisers the loaded archives
// are dropped first; the latter drops the pictures of the menus too.
bool cFEEaSportsExtras::OnAccept(int pad) {
    if (!strcmp(Get("CELL", true)
                    ->AsGridGroup()
                    ->GetSelectedCell()
                    ->GetType(FEELEMENT_TEXT_BUTTON, true)
                    ->mName,
                "CREDITS")) {
        fn_800E2BAC();
    } else if (!strcmp(Get("CELL", true)
                           ->AsGridGroup()
                           ->GetSelectedCell()
                           ->GetType(FEELEMENT_TEXT_BUTTON, true)
                           ->mName,
                       "PRESENTS")) {
        fn_800E2C08();
    }
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes back.
bool cFEEaSportsExtras::OnBack(int pad) {
    mGoingBack = true;
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEEaSportsExtras::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Every row's button is named after the screen it opens. On the way back the layout decides.
void cFEEaSportsExtras::GetNextScreen(char* name) {
    if (!mGoingBack)
        strncpy(name,
                Get("CELL", true)
                    ->AsGridGroup()
                    ->GetSelectedCell()
                    ->GetType(FEELEMENT_TEXT_BUTTON, true)
                    ->mName,
                16);
}
