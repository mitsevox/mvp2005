#include "common/frontend/screens/fefplayorsimmulti.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fetext.h"

// Starts with nothing looked up or chosen.
cFEFPlayOrSimMulti::cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGameCount = 0;
    mUnk138 = 0;
    mUnk13C = -1;
    mUnk1AC = 0;
    mUnk1B0 = 0;
    mUnk1B4 = -1;
    mUnk1B8 = 0;
    mUnk1BC = 0;
    mGameGrid = 0;
    mUnk1C4 = 0;
    mNavBar = 0;
}

// Shows a user whose team has no game that day: hides the teams, the scores and the choice between
// playing and simulating, and writes the reason instead.
void cFEFPlayOrSimMulti::ShowNoGame(int row) {
    mGameGrid->GetCell(row, 0)
        ->AsGroup()
        ->GetPath("CELL/X0Y0/PLAY")
        ->AsTextButton()
        ->SetVisible(false);
    mGameGrid->GetCell(row, 0)
        ->AsGroup()
        ->GetPath("CELL/X1Y0/SIM")
        ->AsTextButton()
        ->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/VS")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/TIME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetVisible(true);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(20293);
    mGameGrid->GetCell(row, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
}

// The selection in the list of games is lit only while the screen has the controller.
void cFEFPlayOrSimMulti::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
}

// Takes the value that the popup of the screen hands back.
void cFEFPlayOrSimMulti::SetUnk1AC(int value) {
    mUnk1AC = value;
}

// Left moves between play and simulate for the selected game.
bool cFEFPlayOrSimMulti::OnLeft(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go.
bool cFEFPlayOrSimMulti::OnLeftReleased(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Right moves between play and simulate for the selected game.
bool cFEFPlayOrSimMulti::OnRight(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go.
bool cFEFPlayOrSimMulti::OnRightReleased(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Remembers which game is selected.
void cFEFPlayOrSimMulti::Unk238() {
    mUnk1B8 = mGameGrid->GetRow();
}

// Moves up in the list of games and lights the choice of the game there.
bool cFEFPlayOrSimMulti::OnUp(int pad) {
    if (mGameGrid->GetRow() > 0) {
        mGameGrid->OnUp();
        Unk8047B15C();
    }
    return true;
}

// Up was let go: the list of games stops scrolling.
bool cFEFPlayOrSimMulti::OnUpReleased(int pad) {
    if (mGameGrid->GetRow() > 0) {
        mGameGrid->OnUpReleased();
        Unk8047B15C();
    }
    return true;
}

// Moves down in the list of games and lights the choice of the game there.
bool cFEFPlayOrSimMulti::OnDown(int pad) {
    if (mGameGrid->GetRow() < mGameCount - 1) {
        mGameGrid->OnDown();
        Unk8047B15C();
    }
    return true;
}

// Down was let go: the list of games stops scrolling.
bool cFEFPlayOrSimMulti::OnDownReleased(int pad) {
    if (mGameGrid->GetRow() < mGameCount - 1) {
        mGameGrid->OnDownReleased();
        Unk8047B15C();
    }
    return true;
}
