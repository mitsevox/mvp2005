#include "common/frontend/screens/feingamectrlrmenu.h"

#include "common/database/gamesettings.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "gc/exception/gameloop.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

#include <stdio.h>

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
// with the new sides. Only a controller with a side can press the last, and it goes back to the pause
// menu only when a side has changed and the game is no short one: if not, it goes on with the game as
// the second does. When the screen came up because a controller was pulled out, the first goes back
// to the game.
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
        game = gGameStore->mGames[0];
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
            game = gGameStore->mGames[0];
            away = GetController(TEAM_AWAY);
            home = GetController(TEAM_HOME);
            if ((mOldAway != away || mOldHome != home) && !game->mConditions->mShortGame)
                Ask(0);
            else
                GoToStart();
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

// Shows the controllers that are plugged in, each on its side or in the middle with arrows to the
// sides that are free. One that was pulled out is hidden and goes back to the middle, and its side
// has nobody.
void cFEIngameCtrlrMenu::Update() {
    cFEControllerMenu::Update();
    int canAccept = 0;
    Get("LEFTARROW", true)->SetVisible(false);
    Get("RIGHTARROW", true)->SetVisible(false);
    int home = GetController(TEAM_HOME);
    int away = GetController(TEAM_AWAY);
    for (int i = 0; i < 4; i++) {
        char name[24];
        char numberName[24];
        char arrowsName[24];
        sprintf(name, "CONTROLLER%d", i + 1);
        sprintf(numberName, "P%d", i + 1);
        cFEElement* controller = Get(name, true);
        cFEElement* number = Get(numberName, true);
        sprintf(arrowsName, "ARROWS%d", i + 1);
        cFEElement* arrows = Get(arrowsName, true);
        arrows->SetVisible(false);
        if (CheckControllerAvailable(i, 0)) {
            controller->SetVisible(true);
            number->SetVisible(true);
            if (away == i) {
                canAccept = 1;
                Get("LEFTARROW", true)->SetVisible(true);
                if (mPlaces[i].mX != mLeftX || mPlaces[i].mY != mLeftY) {
                    Get(name, true)
                        ->MoveTo(mLeftX, mLeftY, cFEManager::sFrameCount, cFEManager::sFrameCount);
                    Get(numberName, true)
                        ->MoveTo(mLeftNumberX, mLeftNumberY, cFEManager::sFrameCount,
                                 cFEManager::sFrameCount);
                }
            } else if (home == i) {
                canAccept = 1;
                Get("RIGHTARROW", true)->SetVisible(true);
                if (mPlaces[i].mX != mRightX || mPlaces[i].mY != mRightY) {
                    Get(name, true)
                        ->MoveTo(mRightX, mRightY, cFEManager::sFrameCount,
                                 cFEManager::sFrameCount);
                    Get(numberName, true)
                        ->MoveTo(mRightNumberX, mRightNumberY, cFEManager::sFrameCount,
                                 cFEManager::sFrameCount);
                }
            } else {
                arrows->SetVisible(true);
                if (home == -1 && IsSideOpen(TEAM_HOME))
                    arrows->AsGroup()->Get("RIGHT", true)->SetVisible(true);
                else
                    arrows->AsGroup()->Get("RIGHT", true)->SetVisible(false);
                if (away == -1 && IsSideOpen(TEAM_AWAY))
                    arrows->AsGroup()->Get("LEFT", true)->SetVisible(true);
                else
                    arrows->AsGroup()->Get("LEFT", true)->SetVisible(false);
            }
        } else {
            if (controller->IsVisible() || number->IsVisible()) {
                controller->SetVisible(false);
                number->SetVisible(false);
            }
            const char* controllers[4] = {"CONTROLLER1", "CONTROLLER2", "CONTROLLER3",
                                          "CONTROLLER4"};
            const char* numbers[4] = {"P1", "P2", "P3", "P4"};
            if (mOldAway != -1 && !CheckControllerAvailable(mOldAway, 0)) {
                Get(controllers[mOldAway], true)
                    ->MoveTo(mPlaces[mOldAway].mX, mPlaces[mOldAway].mY, cFEManager::sFrameCount,
                             cFEManager::sFrameCount);
                Get(numbers[mOldAway], true)
                    ->MoveTo(mPlaces[mOldAway].mNumberX, mPlaces[mOldAway].mNumberY,
                             cFEManager::sFrameCount, cFEManager::sFrameCount);
            }
            if (mOldHome != -1 && !CheckControllerAvailable(mOldHome, 0)) {
                Get(controllers[mOldHome], true)
                    ->MoveTo(mPlaces[mOldHome].mX, mPlaces[mOldHome].mY, cFEManager::sFrameCount,
                             cFEManager::sFrameCount);
                Get(numbers[mOldHome], true)
                    ->MoveTo(mPlaces[mOldHome].mNumberX, mPlaces[mOldHome].mNumberY,
                             cFEManager::sFrameCount, cFEManager::sFrameCount);
            }
            if (i != mOldHome && i != mOldAway) {
                controller->SetX(mPlaces[i].mX);
                controller->SetY(mPlaces[i].mY);
                number->SetX(mPlaces[i].mNumberX);
                number->SetY(mPlaces[i].mNumberY);
            }
            if (i == away)
                SetController(TEAM_AWAY, -1);
            else if (i == home)
                SetController(TEAM_HOME, -1);
        }
    }
    ShowButtons(canAccept);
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
    if (!gGameStore->mGames[0]->mConditions->mShortGame)
        gGameStore->mGames[0]->mConditions->mShortGame = 1;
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
