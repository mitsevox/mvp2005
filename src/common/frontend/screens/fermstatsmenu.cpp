#include "common/frontend/screens/fermstatsmenu.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

#include <string.h>

// Has no state of its own.
cFERmStatsMenu::cFERmStatsMenu(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFERmStatsMenu::Init() {
    cFEMenuScreen::Init();
}

// Finds the menu. The navigation bar offers the accept button and the back button.
void cFERmStatsMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    mCell = Get("CELL", true)->AsGridGroup();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
    navBar->AddBack();
}

// Has nothing of its own to do each frame.
void cFERmStatsMenu::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFERmStatsMenu::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFERmStatsMenu::OnExited() {}

// Nothing to do.
void cFERmStatsMenu::OnBeginFrame() {}

// Nothing to do.
void cFERmStatsMenu::OnEndFrame() {}

// Goes on to the next screen.
bool cFERmStatsMenu::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the screen the way it was entered.
bool cFERmStatsMenu::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in the menu.
bool cFERmStatsMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFERmStatsMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFERmStatsMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFERmStatsMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFERmStatsMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Every row's button is named after the screen it opens.
void cFERmStatsMenu::GetNextScreen(char* name) {
    strcpy(name, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName);
}
