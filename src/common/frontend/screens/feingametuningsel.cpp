#include "common/frontend/screens/feingametuningsel.h"

#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"

// The menu is found when the screen comes up.
cFEIngameTuningSel::cFEIngameTuningSel(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0), mNavBar(0) {}

// Straight back to the game.
bool cFEIngameTuningSel::OnButton4(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        name = "START";
        cFEManager::Get()->GoToScreen(name.mText, this);
        cReturnFromPauseMenuEvent event;
        fn_8037893C(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return true;
}

// Back to the options.
bool cFEIngameTuningSel::OnBack(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// On to the selected options.
bool cFEIngameTuningSel::OnAccept(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        int row = mMenu->GetRow();
        cFESettings::Get()->mData.mUnk660 = row;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// Only the controller that paused the game works. A minigame has no ballpark to show.
void cFEIngameTuningSel::OnEnter() {
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAt(1, 4, 14536);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    mNavBar->Add(1, 6667);
    mNavBar->Add(0, 6669);
    mMenu = GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
    if (GetSceneAt(0)->mBackend->mSettings->GetSceneType() == kSceneTypeBaseball)
        ShowBallpark(Get("DETAILS", true)->AsGroup());
    mMenu->SetVisible(true);
}

// Moves the selection.
bool cFEIngameTuningSel::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEIngameTuningSel::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIngameTuningSel::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEIngameTuningSel::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIngameTuningSel::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRight();
    return true;
}

// The selection stops.
bool cFEIngameTuningSel::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRightReleased();
    return true;
}

// Moves the selection.
bool cFEIngameTuningSel::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeft();
    return true;
}

// The selection stops.
bool cFEIngameTuningSel::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeftReleased();
    return true;
}

// The menu's selection shows only while the screen is on.
void cFEIngameTuningSel::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mMenu->SetHighlighted(enabled);
}

// The front end's pointer picks as the controller does.
bool cFEIngameTuningSel::OnPointer(cFEElement* element, int row, int column, int value) {
    if (mMenu == element)
        OnAccept(cFESettings::Get()->mData.mController);
    return false;
}
