#include "common/frontend/screens/fefnewload.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"

#include <string.h>

// Has no state of its own.
cFEFNewLoad::cFEFNewLoad(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Forgets what was picked the last time.
void cFEFNewLoad::Init() {
    cFEMenuScreen::Init();
    ClearSeasonEndsShown();
}

// Shows the menu of the mode that was chosen before, and hides the one of the other mode.
void cFEFNewLoad::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    if (cFESettings::Get()->IsOwner()) {
        Get("OWNER", true)->SetVisible(true);
        Get("OWNER", true)->SetEnabled(true);
        Get("DYNASTY", true)->SetVisible(false);
        Get("DYNASTY", true)->SetEnabled(false);
        mCell = Get("OWNER", true)->AsGroup()->Get("CELL", true)->AsGridGroup();
    } else if (cFESettings::Get()->IsDynasty()) {
        Get("OWNER", true)->SetVisible(false);
        Get("OWNER", true)->SetEnabled(false);
        Get("DYNASTY", true)->SetVisible(true);
        Get("DYNASTY", true)->SetEnabled(true);
        mCell = Get("DYNASTY", true)->AsGroup()->Get("CELL", true)->AsGridGroup();
    }
}

// Has nothing of its own to do each frame.
void cFEFNewLoad::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFNewLoad::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFNewLoad::OnExited() {}

// Nothing to do.
void cFEFNewLoad::OnBeginFrame() {}

// Nothing to do.
void cFEFNewLoad::OnEndFrame() {}

// Leaves the screen the way it was entered.
bool cFEFNewLoad::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Goes on to the next screen.
bool cFEFNewLoad::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves left in the menu.
bool cFEFNewLoad::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEFNewLoad::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEFNewLoad::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEFNewLoad::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// A pick in the menu goes on to the next screen.
bool cFEFNewLoad::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    }
    return false;
}

// The way out has the name of the selected button, but both modes share the screens for a new one
// and for loading. Before loading, SAVESYS is told what to load.
void cFEFNewLoad::GetNextScreen(char* name) {
    char screen[16];
    const unsigned short* fileName = gLocale->GetText(1552);
    if (cFESettings::Get()->IsOwner())
        fileName = gLocale->GetText(1566);
    strcpy(screen, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName);
    if (!strcmp(screen, "NEWOWNER")) {
        strcpy(screen, "NEWFRANCHISE");
    } else if (!strcmp(screen, "LOADFRANCHISE")) {
        cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_LOAD, DYNASTY_SECTIONS, 0,
                                            fileName);
    } else if (!strcmp(screen, "LOADOWNER")) {
        cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_LOAD, OWNER_SECTIONS, 0,
                                            fileName);
        strcpy(screen, "LOADFRANCHISE");
    }
    strncpy(name, screen, 16);
}
