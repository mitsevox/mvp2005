#include "common/frontend/screens/feigrosterbopt.h"

#include "common/ai/umpire/umpireai.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/feigrosterpopt.h"
#include "common/frontend/screens/fepausemenu.h"

// The menu is found when the screen comes up.
cFEIGRosterBOpt::cFEIGRosterBOpt(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0), mNavBar(0) {}

// Turns on what can be done now. When a player has to be replaced, selects the row for it, a new
// runner or a new batter, and says what has happened.
void cFEIGRosterBOpt::OnEnter() {
    cFEMenuScreen::OnEnter();
    AttachNavBar();
    mMenu = Get("MENUOPTIONS", true)->AsGridGroup();
    EnableChoices();
    ShowBallpark(Get("DETAILS", true)->AsGroup());
    SetOwnId(cFESettings::Get()->mData.mController);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ROSTER_INVALID) {
        unsigned short text[1000];
        int playerID;
        bool isPlayOver = false;
        int side = cFESettings::Get()->mData.mBattingLineupSide;
        int controller = lbl_806192E0->mGames[0]->mSettings->GetController(side);
        cFESettings::Get()->mData.mController = controller;
        SetOwnId(controller);
        cTPScene* scene = GetSceneAt(0);
        int problem = scene->mUnk700->GetLineupProblem(side, &playerID);
        cPlayer* player = scene->GetPlayerByID(side, playerID);
        cPlayer* batter = scene->GetCurrentBatter();
        if (batter->mIntB6C)
            isPlayOver = scene->mUnk700->mUmpireAI->GetPlayEndCode() == 5;
        if (isPlayOver || (player && (player->GetFlag04_2() || player->IsDoneRunning())) ||
            scene->mBackend->mGame.GetState()->mState.GetOuts() == 3) {
            mMenu->SetCellEnabled(CHOICE_PINCH_HIT, 0, true);
            mMenu->SetRow(CHOICE_PINCH_HIT);
        } else {
            mMenu->SetCellEnabled(CHOICE_PINCH_RUN, 0, true);
            mMenu->SetRow(CHOICE_PINCH_RUN);
        }
        switch (problem) {
        case LINEUP_PITCHER_INJURED:
        case LINEUP_FIELDER_INJURED:
            cFEIGRosterPOpt::FormatInjury(text, 1);
            break;
        case LINEUP_PITCHER_EJECTED:
        case LINEUP_FIELDER_EJECTED:
            cFEIGRosterPOpt::FormatEjection(text, 1);
            break;
        default:
            cFEIGRosterPOpt::FormatInjury(text, 1);
            break;
        }
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->SetPad(cFEPopup::PAD_OWNER);
        popup->SetOwnId(cFESettings::Get()->mData.mController);
        popup->Set(this, OnMessageRead, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0, 0,
                   false);
        popup->Open();
    }
}

// Goes on to the row that was selected.
void cFEIGRosterBOpt::OnMessageRead(int choice, cFEMenuScreen* owner) {
    owner->OnNavBar(2, cFESettings::Get()->mData.mController);
}

// Nothing of its own to do.
void cFEIGRosterBOpt::OnExit() {
    cFEMenuScreen::OnExit();
}

// The buttons at the bottom: back, back to the game, and pick.
void cFEIGRosterBOpt::AttachNavBar() {
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6667, 0);
    mNavBar->AddAt(1, 4, 14536, 1);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    mNavBar->Add(0, 6669, 2);
}

// Moves the selection.
bool cFEIGRosterBOpt::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEIGRosterBOpt::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterBOpt::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEIGRosterBOpt::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterBOpt::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRight();
    return true;
}

// The selection stops.
bool cFEIGRosterBOpt::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRightReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterBOpt::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeft();
    return true;
}

// The selection stops.
bool cFEIGRosterBOpt::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeftReleased();
    return true;
}

// Turns on the substitutions that the rules and the bench allow.
void cFEIGRosterBOpt::EnableChoices() {
    cTPScene* scene = GetSceneAt(0);
    int side = cFEPauseMenu::GetPausedSide();
    cFEGridGroup* menu = mMenu;
    bool canPinchHit = CanPinchHit(scene, side);
    bool canPinchRun = CanPinchRun(scene, side);
    bool canDoubleSwitch = CanDoubleSwitch(scene, side);
    menu->SetCellEnabled(CHOICE_PINCH_HIT, 0, canPinchHit);
    menu->SetCellEnabled(CHOICE_PINCH_RUN, 0, canPinchRun);
    menu->SetCellEnabled(CHOICE_DOUBLE_SWITCH, 0, canDoubleSwitch);
}

// The pointer picks a row.
bool cFEIGRosterBOpt::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        Pick(column);
        return true;
    }
    return false;
}

// The row is named for its screen.
void cFEIGRosterBOpt::GetNextScreen(char* name) {
    strncpy(name, mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// Back to the manager's menu, back to the game, or on to the row that is selected.
void cFEIGRosterBOpt::OnNavBar(int command, int pad) {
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

// Goes to the screen of a row.
void cFEIGRosterBOpt::Pick(int row) {
    switch (row) {
    case CHOICE_PINCH_HIT:
    case CHOICE_PINCH_RUN:
    case CHOICE_DOUBLE_SWITCH:
    case 3:
        cFEManager::Get()->GoToNextScreen(this);
        break;
    }
}
