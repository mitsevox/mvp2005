#include "common/frontend/screens/feingameboxscore.h"

#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"

// Everything is found when the screen comes up.
cFEIngameBoxScore::cFEIngameBoxScore(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(0), mGameOver(0) {}

// The pointer takes hold of the table: keeps where it is.
void cFEIngameBoxScore::Unk238() {
    cFEGridGroup* cells = Get("CELL", true)->AsGridGroup();
    mRow = cells->GetFirstVisibleRow();
    mColumn = cells->GetFirstVisibleColumn();
}

// The pointer lets go: moves the names along with the table.
void cFEIngameBoxScore::Unk240() {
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
        fn_8037893C(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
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
