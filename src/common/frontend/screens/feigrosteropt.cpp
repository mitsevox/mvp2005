#include "common/frontend/screens/feigrosteropt.h"

#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/fepausemenu.h"

// The menu is found when the screen comes up.
cFEIGRosterOpt::cFEIGRosterOpt(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0), mNavBar(0) {}

// Turns on the menu for what the club of the player does now.
void cFEIGRosterOpt::OnEnter() {
    cFEMenuScreen::OnEnter();
    ReadPadBackendWord();
    cTPScene* scene = GetSceneAt(0);
    AttachNavBar();
    mMenu = Get("MENUOPTIONS", true)->AsGridGroup();
    bool isFielding = cFEPauseMenu::GetPausedSide() ==
                      scene->mBackend->mGame.GetState()->mState.GetFieldingSide();
    bool isBatting = !isFielding;
    mMenu->SetCellEnabled(CHOICE_FIELDING, 0, isFielding);
    mMenu->SetCellEnabled(CHOICE_BATTING, 0, isBatting);
    ShowBallpark(Get("DETAILS", true)->AsGroup());
    SetOwnId(cFESettings::Get()->mData.mController);
}

// Nothing of its own to do.
void cFEIGRosterOpt::OnExit() {
    cFEMenuScreen::OnExit();
}

// The buttons at the bottom: back, back to the game, and pick.
void cFEIGRosterOpt::AttachNavBar() {
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6667, 0);
    mNavBar->AddAt(1, 4, 14536, 1);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    mNavBar->Add(0, 6669, 2);
}

// Moves the selection.
bool cFEIGRosterOpt::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEIGRosterOpt::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterOpt::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEIGRosterOpt::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterOpt::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRight();
    return true;
}

// The selection stops.
bool cFEIGRosterOpt::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRightReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterOpt::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeft();
    return true;
}

// The selection stops.
bool cFEIGRosterOpt::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeftReleased();
    return true;
}

// The pointer picks a row.
bool cFEIGRosterOpt::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        Pick(column);
        return true;
    }
    return false;
}

// The row is named for its screen.
void cFEIGRosterOpt::GetNextScreen(char* name) {
    strncpy(name, mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// Back to the pause menu, back to the game, or on to the row that is selected.
void cFEIGRosterOpt::OnNavBar(int command, int pad) {
    const char* next = 0;
    switch (command) {
    case 0:
        next = "BACK";
        break;
    case 1: {
        next = "START";
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
        break;
    }
    case 2:
        if (cFESettings::Get()->mData.mController == pad) {
            Pick(mMenu->GetRow());
            return;
        }
        break;
    }
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        name = next;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Goes to the screen of a row. The rosters are shown for one of the clubs.
void cFEIGRosterOpt::Pick(int row) {
    switch (row) {
    case CHOICE_BATTING:
    case CHOICE_FIELDING:
        break;
    case CHOICE_ROSTER:
        OpenManagerMenu(0);
        break;
    case CHOICE_OPPONENT_ROSTER:
        OpenManagerMenu(1);
        break;
    }
    cFEManager::Get()->GoToNextScreen(this);
}

// Tells the game whose menu is opened: that of the player who paused the game or of the opponent.
void cFEIGRosterOpt::OpenManagerMenu(int isOpponent) {
    int side = cFEPauseMenu::GetPausedSide();
    if (isOpponent == 1)
        side = side == 0;
    cTPScene* scene = GetSceneAt(0);
    scene->mManagerMenuSide = side;
    scene->SetManagerMenuOpen(1);
}
