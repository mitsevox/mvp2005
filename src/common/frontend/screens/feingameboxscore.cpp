#include "common/frontend/screens/feingameboxscore.h"

#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feboxscore.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"

// Everything is found when the screen comes up.
cFEIngameBoxScore::cFEIngameBoxScore(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(0), mGameOver(0) {}

// Before the buttons are handled: keeps where the table is.
void cFEIngameBoxScore::OnBeginFrame() {
    cFEGridGroup* cells = Get("CELL", true)->AsGridGroup();
    mRow = cells->GetFirstVisibleRow();
    mColumn = cells->GetFirstVisibleColumn();
}

// After the buttons: moves the names along with the table.
void cFEIngameBoxScore::OnEndFrame() {
    cFEGridGroup* cells = Get("CELL", true)->AsGridGroup();
    int row = cells->GetFirstVisibleRow();
    if (row != mRow) {
        cFEGridGroup* names = Get("FIRSTCELL", true)->AsGridGroup();
        names->SetFirstVisibleRow(row);
        names->SetHighlighted(true);
        names->SetHighlighted(false);
    }
}

// Goes straight back to the game.
bool cFEIngameBoxScore::OnButton4(int pad) {
    if (!mGameOver && cFESettings::Get()->mData.mController == pad) {
        cFEManager::Get()->GoToNextScreen(this);
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return true;
}

// There is nothing to pick.
bool cFEIngameBoxScore::OnAccept(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad) {
    }
    return true;
}

// Leaves the screen.
bool cFEIngameBoxScore::OnBack(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The screen that opened this one follows.
void cFEIngameBoxScore::GetNextScreen(char* name) {
    name[0] = 0;
}

// Fills the screen: who has paused the game unless it is over, the situation, the score by innings
// and the box score of both clubs. The way back to the game is only there while it goes on.
void cFEIngameBoxScore::OnEnter() {
    cBackend* game = GetSceneAt(0)->mBackend;
    cFEText* paused = Get("GAMEPAUSED", true)->AsGroup()->Get("TX1", true)->AsText();
    mGameOver = game->mGameOver;
    if (mGameOver)
        paused->SetVisible(false);
    else
        paused->SetText(GetSceneAt(0)->mBackend->GetSettings()->GetUserName(
            cFESettings::Get()->mData.mController));
    ShowGameSituation(Get("BASEBALLCENTER", true)->AsGroup());
    cFEGridGroup* scoreboard = Get("SCOREBOARD", true)->AsGridGroup();
    ShowLineScore(game, mGameOver, scoreboard, 1, 0);

    cFEBoxScore boxScore;
    boxScore.Init(Get("FIRSTCELL", true)->AsGridGroup(), Get("CELL", true)->AsGridGroup(), game, 0);
    boxScore.SetSideCount(2);
    boxScore.SetSide(0, TEAM_AWAY);
    boxScore.SetSide(1, TEAM_HOME);
    boxScore.Show();
    Get("CELL", true)->AsGridGroup()->SetRow(5);
    Get("FIRSTCELL", true)->AsGridGroup()->SetRow(5);

    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6667);
    if (!mGameOver)
        mNavBar->AddAt(1, 4, 14536);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
}

// Nothing of its own.
void cFEIngameBoxScore::OnExit() {
    cFEMenuScreen::OnExit();
}

// The names and the table move together.
bool cFEIngameBoxScore::OnUp(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad) {
        Get("FIRSTCELL", true)->AsGridGroup()->OnUp();
        Get("CELL", true)->AsGridGroup()->OnUp();
    }
    return true;
}

// Both stop.
bool cFEIngameBoxScore::OnUpReleased(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad) {
        Get("FIRSTCELL", true)->AsGridGroup()->OnUpReleased();
        Get("CELL", true)->AsGridGroup()->OnUpReleased();
    }
    return true;
}

// The names and the table move together.
bool cFEIngameBoxScore::OnDown(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad) {
        Get("FIRSTCELL", true)->AsGridGroup()->OnDown();
        Get("CELL", true)->AsGridGroup()->OnDown();
    }
    return true;
}

// Both stop.
bool cFEIngameBoxScore::OnDownReleased(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad) {
        Get("FIRSTCELL", true)->AsGridGroup()->OnDownReleased();
        Get("CELL", true)->AsGridGroup()->OnDownReleased();
    }
    return true;
}

// Only the table moves sideways.
bool cFEIngameBoxScore::OnRight(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad)
        Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// It stops.
bool cFEIngameBoxScore::OnRightReleased(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad)
        Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Only the table moves sideways.
bool cFEIngameBoxScore::OnLeft(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad)
        Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// It stops.
bool cFEIngameBoxScore::OnLeftReleased(int pad) {
    if (mGameOver || cFESettings::Get()->mData.mController == pad)
        Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}
