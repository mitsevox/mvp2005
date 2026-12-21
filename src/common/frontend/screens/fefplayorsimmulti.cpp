#include "common/frontend/screens/fefplayorsimmulti.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFPlayOrSimMulti::cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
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

// The selection in the list of games is lit only while the screen has the controller.
void cFEFPlayOrSimMulti::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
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
