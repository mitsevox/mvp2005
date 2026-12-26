#include "common/frontend/screens/femymvp.h"

#include <string.h>

#include "common/database/databasetablemanager.h"
#include "common/database/databaselocale.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

// Starts with nothing looked up or chosen.
cFEMyMvp::cFEMyMvp(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
}

// Greets the user by name. Without a selected profile the help is shown, and of the menu's rows
// from the second to the fifth only the second can be picked. In franchise mode that second row is
// off.
void cFEMyMvp::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->AddAccept(COMMAND_ACCEPT);
    AddProfileButton(navBar, COMMAND_PROFILES);
    mMenu = Get("MENU", true)->AsGridGroup();
    cDatabaseTableManager* database = gDatabase;
    int profile = database->GetSelectedStoredRow();
    if (profile == -1) {
        Get("HELP", true)->SetVisible(true);
        GetPath("USER/USERNAME")->AsText()->SetTextId(1203);
        GetPath("CONSOLE/TEXT/MENU")->AsGridGroup()->SetRowEnabled(1, true);
        GetPath("CONSOLE/TEXT/MENU")->AsGridGroup()->SetRowEnabled(2, false);
        GetPath("CONSOLE/TEXT/MENU")->AsGridGroup()->SetRowEnabled(3, false);
        GetPath("CONSOLE/TEXT/MENU")->AsGridGroup()->SetRowEnabled(4, false);
    } else {
        Get("HELP", true)->SetVisible(false);
        unsigned short name[9];
        database->CopyRowLabel(profile, name, 9);
        GetPath("USER/USERNAME")->AsText()->SetText(name);
    }
    if (cFESettings::Get()->IsFranchise())
        GetPath("CONSOLE/TEXT/MENU")->AsGridGroup()->SetRowEnabled(1, false);
}

// Moves up in the menu.
bool cFEMyMvp::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEMyMvp::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEMyMvp::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEMyMvp::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Goes to the profiles, back, or to the screen that the selected row is named after, if the row is
// on. SAVE and LOAD first set the card screen up for the profiles. In franchise mode back leads to
// ADVANCE, or to ADV_PSM while the day has games left to play or simulate.
void cFEMyMvp::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_PROFILES:
        name = "PROFILES";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_BACK:
        if (cFESettings::Get()->IsFranchise()) {
            if (cFESettings::Get()->mData.GetGamesToPlay() == 0)
                name = "ADVANCE";
            else
                name = "ADV_PSM";
        } else {
            name = "BACK";
        }
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ACCEPT: {
        const char* action = mMenu->GetSelectedCell()->GetType(FEELEMENT_BUTTON, true)->mName;
        if (!strcmp(action, "SAVE")) {
            const unsigned short* fileName = gLocale->GetText(1549);
            cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_SAVE,
                                                SECTION_PROFILE_HEADERS, 0, fileName);
        } else if (!strcmp(action, "LOAD")) {
            const unsigned short* fileName = gLocale->GetText(1549);
            cFESettings::Get()->mData.SetCardAccess(cFECardAccess::ACTION_LOAD,
                                                SECTION_PROFILE_HEADERS, 0, fileName);
        }
        if (mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->IsEnabled()) {
            name = action;
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    }
    }
}

// The pointer presses the button.
bool cFEMyMvp::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(COMMAND_ACCEPT, GetId());
    return true;
}

// Offers the user profile on the navigation bar.
void cFEMyMvp::OfferProfile() {
    AddProfileButton((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"), COMMAND_PROFILES);
}
