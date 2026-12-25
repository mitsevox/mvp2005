#include "common/frontend/screens/fegamemodes.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/femainmenu.h"
#include "common/frontend/screens/screens_all.h"

#include <string.h>

// Set in the build for the disc of a magazine.
extern bool gOdmTest;

// Offers the back and accept buttons. On the disc of a magazine the faces of players show too.
void cFEGameModes::OnEnter() {
    if (gOdmTest) {
        cOnDemandManager::Get()->SetFileLimit(9);
        Get("ODMTEST", true)->SetVisible(true);
    }
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
}

// Leaves the screen the way it was entered.
bool cFEGameModes::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Remembers who pressed the button and opens the selected screen. The sixth row, MANAGER, asks
// first.
bool cFEGameModes::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    if (GetPath("GCPC/TEXT/MENU")->AsGridGroup()->GetRow() == 5) {
        popup->Set(this, OnManagerAnswer, 0, 20330, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        popup->Open();
        return false;
    }
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The answer to the question of the row MANAGER.
void cFEGameModes::OnManagerAnswer(int choice, cFEMenuScreen* owner) {
    cFEScreenName name;
    name = "MANAGER";
    switch (choice) {
    case 0:
        break;
    case 1:
        owner->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name.mText, owner);
        break;
    }
}

// The next screen is the one the selected row is named after. The build for the disc of a magazine
// goes back instead.
void cFEGameModes::GetNextScreen(char* name) {
    if (gOdmTest) {
        strncpy(name, "BACK", 16);
    } else {
        strncpy(name,
                Get("MENU", true)
                    ->AsGridGroup()
                    ->GetSelectedCell()
                    ->GetType(FEELEMENT_BUTTON, true)
                    ->mName,
                16);
        if (!strcmp(name, "MVPONLINE"))
            strncpy(name, "MVPONLINE_R", 16);
    }
}

// Moves up in the menu.
bool cFEGameModes::OnUp(int pad) {
    Get("MENU", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEGameModes::OnUpReleased(int pad) {
    Get("MENU", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEGameModes::OnDown(int pad) {
    Get("MENU", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEGameModes::OnDownReleased(int pad) {
    Get("MENU", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// The pointer opens the screen it is on. The row MANAGER asks first.
bool cFEGameModes::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (!strcmp(Get("MENU", true)
                    ->AsGridGroup()
                    ->GetSelectedCell()
                    ->GetType(FEELEMENT_BUTTON, true)
                    ->mName,
                "MANAGER")) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnManagerAnswer, 0, 20330, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        popup->Open();
        return false;
    }
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The test of loading while the menus are up: puts the faces of four players on the screen, and
// half of the time, by chance, goes on to the next screen.
void cFEGameModes::ShowFaces() {
    cFEShape* face1 = Get("FACE1", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face1, PickRandomPlayer());
    cFEShape* face2 = Get("FACE2", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face2, PickRandomPlayer());
    cFEShape* face3 = Get("FACE3", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face3, PickRandomPlayer());
    cFEShape* face4 = Get("FACE4", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face4, PickRandomPlayer());
    int chance = RangedRandInt(1000);
    if (chance < 500)
        cFEManager::Get()->GoToNextScreen(this);
}

// On the disc of a magazine the faces of the players are kept up to date.
void cFEGameModes::Update() {
    cFEMenuScreen::Update();
    if (gOdmTest)
        ShowFaces();
}

// Stops loading the faces.
void cFEGameModes::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}
