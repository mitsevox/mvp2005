#include "common/frontend/screens/feingamectrlrmenu.h"

#include "common/database/gamesettings.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "gc/exception/gameloop.h"
#include "common/audio/audio.h"

#include <stdio.h>

int CheckControllerAvailable(int slot, int checkMode);

// Everything is read when the layout is there.
cFEIngameCtrlrMenu::cFEIngameCtrlrMenu(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEControllerMenu(name, visible, enabled, x, y, width, height, layer) {}

// Reads the places that the layout marks, and hides the controllers.
void cFEIngameCtrlrMenu::Init() {
    cFEControllerMenu::Init();
    mRightX = Get("RIGHTMARKER", true)->mX;
    mRightY = Get("RIGHTMARKER", true)->mY;
    mLeftX = Get("LEFTMARKER", true)->mX;
    mLeftY = Get("LEFTMARKER", true)->mY;
    mRightNumberX = Get("HIDDENRIGHTP", true)->mX;
    mRightNumberY = Get("HIDDENRIGHTP", true)->mY;
    mLeftNumberX = Get("HIDDENLEFTP", true)->mX;
    mLeftNumberY = Get("HIDDENLEFTP", true)->mY;
    for (int i = 0; i < 4; ++i) {
        char name[24];
        sprintf(name, "CONTROLLER%d", i + 1);
        mPlaces[i].mX = Get(name, true)->mX;
        mPlaces[i].mY = Get(name, true)->mY;
        Get(name, true)->SetVisible(false);
        sprintf(name, "P%d", i + 1);
        mPlaces[i].mNumberX = Get(name, true)->mX;
        mPlaces[i].mNumberY = Get(name, true)->mY;
        Get(name, true)->SetVisible(false);
        sprintf(name, "ARROWS%d", i + 1);
        Get(name, true)->SetVisible(false);
    }
    Get("RIGHTARROW", true)->SetVisible(false);
    Get("LEFTARROW", true)->SetVisible(false);
    cFEElement* grid = GetType(FEELEMENT_GRID_GROUP, false);
    grid->SetLayer(grid->mLayer + 1);
}

// Keeps who had the sides.
void cFEIngameCtrlrMenu::Show() {
    cFEControllerMenu::Show();
    mOldHome = GetController(TEAM_HOME);
    mOldAway = GetController(TEAM_AWAY);
}

// Every controller starts in the middle, but those that play start at their side.
void cFEIngameCtrlrMenu::OnEnter() {
    cFEControllerMenu::OnEnter();
    Show();
    const char* controllers[4] = {"CONTROLLER1", "CONTROLLER2", "CONTROLLER3", "CONTROLLER4"};
    const char* numbers[4] = {"P1", "P2", "P3", "P4"};
    for (int i = 0; i < 4; ++i) {
        Get(controllers[i], true)
            ->MoveTo(mPlaces[i].mX, mPlaces[i].mY, cFEManager::sFrameCount,
                     cFEManager::sFrameCount);
        Get(numbers[i], true)
            ->MoveTo(mPlaces[i].mNumberX, mPlaces[i].mNumberY, cFEManager::sFrameCount,
                     cFEManager::sFrameCount);
    }
    if (mOldHome != -1) {
        Get(controllers[mOldHome], true)
            ->MoveTo(mRightX, mRightY, cFEManager::sFrameCount, cFEManager::sFrameCount);
        Get(numbers[mOldHome], true)
            ->MoveTo(mRightNumberX, mRightNumberY, cFEManager::sFrameCount,
                     cFEManager::sFrameCount);
    }
    if (mOldAway != -1) {
        Get(controllers[mOldAway], true)
            ->MoveTo(mLeftX, mLeftY, cFEManager::sFrameCount, cFEManager::sFrameCount);
        Get(numbers[mOldAway], true)
            ->MoveTo(mLeftNumberX, mLeftNumberY, cFEManager::sFrameCount, cFEManager::sFrameCount);
    }
}

// The three buttons of the bar: back with the old sides, on with the game, or back to the pause menu
// with the new sides. Only a controller with a side can do the last. When the screen came up because
// a controller was pulled out, the first goes back to the game.
void cFEIngameCtrlrMenu::OnNavBar(int command, int pad) {
    cBackend* game;
    int away;
    int home;
    switch (command) {
    case 0: {
        cFEScreenName name;
        SetController(TEAM_HOME, mOldHome);
        SetController(TEAM_AWAY, mOldAway);
        if (cFESettings::Get()->GetStamp() == FE_STAMP_INACTIVECONTROLLER) {
            gFirstGameLoop->mPaused = false;
            EnableControllerRumble();
            cReturnFromPauseMenuEvent event;
            RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
            name = "EVENT_GOTOGAME";
        }
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case 1:
        game = lbl_806192E0->mGames[0];
        away = GetController(TEAM_AWAY);
        home = GetController(TEAM_HOME);
        if ((mOldAway != away || mOldHome != home) && !game->mConditions->mShortGame)
            Ask(1);
        else
            GoToStart();
        break;
    case 2: {
        mPad = pad;
        int side = GetSide(pad);
        if (side != -1) {
            game = lbl_806192E0->mGames[0];
            away = GetController(TEAM_AWAY);
            home = GetController(TEAM_HOME);
            if ((mOldAway != away || mOldHome != home) && !game->mConditions->mShortGame)
                Ask(0);
            else
                GoToMenu();
        }
        break;
    }
    }
}

// From the left to the middle, and from the middle to the right if nobody is there.
bool cFEIngameCtrlrMenu::OnRight(int pad) {
    FrontendAudio::Get()->Play(156);
    const char* controllers[4] = {"CONTROLLER1", "CONTROLLER2", "CONTROLLER3", "CONTROLLER4"};
    const char* numbers[4] = {"P1", "P2", "P3", "P4"};
    cFEElement* controller = Get(controllers[pad], true);
    cFEElement* number = Get(numbers[pad], true);
    switch (GetSide(pad)) {
    case TEAM_HOME:
        break;
    case TEAM_AWAY:
        controller->MoveTo(mPlaces[pad].mX, mPlaces[pad].mY, cFEManager::sFrameCount,
                           cFEManager::sFrameCount + 12);
        number->MoveTo(mPlaces[pad].mNumberX, mPlaces[pad].mNumberY, cFEManager::sFrameCount,
                       cFEManager::sFrameCount + 12);
        SetController(TEAM_AWAY, -1);
        break;
    case -1:
        if (GetController(TEAM_HOME) == -1 && IsSideOpen(TEAM_HOME)) {
            controller->MoveTo(mRightX, mRightY, cFEManager::sFrameCount,
                               cFEManager::sFrameCount + 12);
            number->MoveTo(mRightNumberX, mRightNumberY, cFEManager::sFrameCount,
                           cFEManager::sFrameCount + 12);
            SetController(TEAM_HOME, pad);
        }
        break;
    }
    return true;
}

// The same the other way.
bool cFEIngameCtrlrMenu::OnLeft(int pad) {
    FrontendAudio::Get()->Play(155);
    const char* controllers[4] = {"CONTROLLER1", "CONTROLLER2", "CONTROLLER3", "CONTROLLER4"};
    const char* numbers[4] = {"P1", "P2", "P3", "P4"};
    cFEElement* controller = Get(controllers[pad], true);
    cFEElement* number = Get(numbers[pad], true);
    switch (GetSide(pad)) {
    case TEAM_AWAY:
        break;
    case TEAM_HOME:
        controller->MoveTo(mPlaces[pad].mX, mPlaces[pad].mY, cFEManager::sFrameCount,
                           cFEManager::sFrameCount + 12);
        number->MoveTo(mPlaces[pad].mNumberX, mPlaces[pad].mNumberY, cFEManager::sFrameCount,
                       cFEManager::sFrameCount + 12);
        SetController(TEAM_HOME, -1);
        break;
    case -1:
        if (GetController(TEAM_AWAY) == -1 && IsSideOpen(TEAM_AWAY)) {
            controller->MoveTo(mLeftX, mLeftY, cFEManager::sFrameCount,
                               cFEManager::sFrameCount + 12);
            number->MoveTo(mLeftNumberX, mLeftNumberY, cFEManager::sFrameCount,
                           cFEManager::sFrameCount + 12);
            SetController(TEAM_AWAY, pad);
        }
        break;
    }
    return true;
}

// Also hides the arrow and the logo of the side.
void cFEIngameCtrlrMenu::SetClosedSide(int side) {
    cFEGroup* backs = Get("SIDECONTROLLERS", true)->AsGroup();
    if (side == TEAM_AWAY) {
        Get("LOGOLEFT", true)->SetVisible(false);
        backs->Get("LEFTSIDE", true)->SetVisible(false);
    } else {
        Get("LOGORIGHT", true)->SetVisible(false);
        backs->Get("RIGHTSIDE", true)->SetVisible(false);
    }
    cFEControllerMenu::SetClosedSide(side);
}

// The game no longer counts.
void cFEIngameCtrlrMenu::EndRankedGame() {
    if (!lbl_806192E0->mGames[0]->mConditions->mShortGame)
        lbl_806192E0->mGames[0]->mConditions->mShortGame = 1;
}

// Gives the pause menu to the controller that asked, or to one that played before. When a
// controller was pulled out, there was no pause menu yet.
void cFEIngameCtrlrMenu::GoToMenu() {
    bool unplugged = cFESettings::Get()->GetStamp() == FE_STAMP_INACTIVECONTROLLER;
    if (!CheckControllerAvailable(mPad, 0))
        mPad = mOldHome == -1 ? mOldAway : mOldHome;
    cFESettings::Get()->mData.mController = mPad;
    cFEScreenName name;
    name = "PAUSEMENU";
    cFEManager::Get()->GoToScreen(name.mText, this);
    if (unplugged) {
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
}
