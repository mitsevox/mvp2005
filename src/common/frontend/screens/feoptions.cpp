#include "common/frontend/screens/feoptions.h"

#include "common/database/databaselocale.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEOptions::cFEOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFEOptions::~cFEOptions() {}

// The navigation bar offers the back button and the accept button.
void cFEOptions::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    mCell = Get("CELL", true)->AsGridGroup();
}

// Has nothing of its own to do each frame.
void cFEOptions::Update() {
    cFEMenuScreen::Update();
}

// Remembers who pressed the button, and opens the selected menu.
bool cFEOptions::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the screen the way it was entered.
bool cFEOptions::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in the menu.
bool cFEOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEOptions::OnPointer(cFEElement* element, int cell, int row, int column) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The way out has the name of the selected button. The buttons for the memory card also say what
// SAVESYS is to do with the options.
void cFEOptions::GetNextScreen(char* name) {
    const char* option = mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
    const unsigned short* fileName = gLocale->GetText(1550);
    const unsigned short* deletedName = gLocale->GetText(1550);
    if (!strcmp(option, "SAVEOPTIONS"))
        cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_SAVE,
                                            cFECardAccess::SECTIONS_SETTINGS, 0, fileName);
    else if (!strcmp(option, "LOADOPTIONS"))
        cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_LOAD,
                                            cFECardAccess::SECTIONS_SETTINGS, 0, fileName);
    else if (!strcmp(option, "DELETEFILES"))
        cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_DELETE,
                                            cFECardAccess::SECTIONS_SETTINGS, 0, deletedName);
    strncpy(name, option, 16);
}
