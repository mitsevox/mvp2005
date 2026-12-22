#include "common/frontend/screens/femainmenu.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fedemo.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ondemandmanager.h"
#include "unk/unk_8043FDB8.h"

#include <string.h>

// Set in the build for the magazine disc.
extern int gOdmTest;

// Puts one of the names in the table 0x806193B8 to use, by its number.
extern "C" void fn_8007FDD4(cDatabaseTableManager* manager, int);

// Has the database start over with the first name of its table. The build for the magazine disc
// also shows faces of players.
void cFEMainMenu::Init() {
    cFEMenuScreen::Init();
    fn_8007FDD4(lbl_8061930C, 0);
    if (gOdmTest)
        cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading the faces.
void cFEMainMenu::OnExit() {
    if (gOdmTest)
        cOnDemandManager::Get()->CancelLoads();
}

// Draws a random number and does nothing with it.
void cFEMainMenu::Unk804DEA24() {
    RangedRandInt(87);
}

// Any button keeps the demonstration from starting.
bool cFEMainMenu::Unk1F0(int pad) {
    mDemo.ResetIdleTime();
    return true;
}

// Moves up in the menu.
bool cFEMainMenu::OnUp(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEMainMenu::OnUpReleased(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEMainMenu::OnDown(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEMainMenu::OnDownReleased(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Remembers who pressed the button, and opens the selected screen.
bool cFEMainMenu::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Takes the button and does nothing with it.
bool cFEMainMenu::OnPrevious(int pad) {
    return true;
}

// The answer to the question whether to quit. Nothing happens on the console.
void cFEMainMenu::OnQuitAnswer(int choice, cFEMenuScreen* owner) {}

// The pointer opens the screen it is on. The row that quits the game asks first.
bool cFEMainMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    mDemo.ResetIdleTime();
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    if (element == grid) {
        if (!strcmp(grid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, "QUIT")) {
            mPopup->Set(this, OnQuitAnswer, MayNotLeave, 15223, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
            mPopup->Open();
        } else {
            cFEManager::Get()->GoToNextScreen(this);
            return true;
        }
    }
    return false;
}

// The selection in the menu is lit only while the screen has the controller.
void cFEMainMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("CELL", true)->AsGridGroup()->SetHighlighted(enabled);
}

// The first command opens the profiles, the second a screen for testing stadiums.
void cFEMainMenu::OnNavBar(int command, int pad) {
    if (!command) {
        mDemo.ResetIdleTime();
        cFEScreenName name;
        name = "PROFILES";
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if (command == 1) {
        cFEScreenName name;
        name = "STADIUMTEST";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// The list of profiles was closed: its button comes back.
void cFEMainMenu::Unk290() {
    mDemo.ResetIdleTime();
    AddProfileButton((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"), 0);
}

// Asks a new player whether to make a profile.
void cFEMainMenu::AskForProfile() {
    mPopup->Set(this, OnProfileAnswer, 0, 22211, 2, 450, 1, 1000, 1001, 0, 0, 0, 0);
    mPopup->Unk2A0(1);
    mPopup->Open();
}

// The answer to AskForProfile.
void cFEMainMenu::OnProfileAnswer(int choice, cFEMenuScreen* owner) {
    cFEScreenName name;
    if (choice != 1) {
        name = "NEWPROFILE";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}
