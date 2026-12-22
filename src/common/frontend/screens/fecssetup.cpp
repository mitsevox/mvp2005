#include "common/frontend/screens/fecssetup.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"

// No part is chosen yet.
cFECsSetup::cFECsSetup(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPicture = 0;
    mTitle = 0;
    mRename = 0;
    mSetup = 0;
    mCollection = 0;
    mNavBar = 0;
    mKeyboard = 0;
    mUnk150 = 0;
    for (int i = 0; i < 13; i++)
        mParts[i].Clear();
    mCollection = lbl_8061930C->GetOwnerStadium();
}

// The tenth row of the menu can be used only when the ninth part of the stadium is not the first
// choice.
void cFECsSetup::Update() {
    cFEMenuScreen::Update();
    if (!mParts[8].mList->GetIndex())
        mSetup->SetCellEnabled(9, 0, false);
    else
        mSetup->SetCellEnabled(9, 0, true);
}

// Stops loading pictures.
void cFECsSetup::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The keyboard was closed: hands the new name of the stadium to the screen.
void cFECsSetup::OnNameEntered(const unsigned short* name, int screen) {
    ((cFECsSetup*)cFEManager::Get()->GetScreen("CSSETUP"))->SetName(name);
}

// The keyboard has a new name for the ballpark: shows it.
void cFECsSetup::SetName(const unsigned short* name) {
    mUnk150 = 1;
    mTitle->SetText(name);
    mRename->SetText(name);
}

// Moves down in the menu.
bool cFECsSetup::OnDown(int pad) {
    mSetup->OnDown();
    ShowSelectedPart(mSetup->GetRow());
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFECsSetup::OnDownReleased(int pad) {
    mSetup->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFECsSetup::OnUp(int pad) {
    mSetup->OnUp();
    ShowSelectedPart(mSetup->GetRow());
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFECsSetup::OnUpReleased(int pad) {
    mSetup->OnUpReleased();
    return true;
}

// Moves right in the menu.
bool cFECsSetup::OnRight(int pad) {
    mSetup->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFECsSetup::OnRightReleased(int pad) {
    mSetup->OnRightReleased();
    return true;
}

// Moves left in the menu.
bool cFECsSetup::OnLeft(int pad) {
    mSetup->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFECsSetup::OnLeftReleased(int pad) {
    mSetup->OnLeftReleased();
    return true;
}
