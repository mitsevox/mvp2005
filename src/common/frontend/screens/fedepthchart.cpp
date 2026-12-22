#include "common/frontend/screens/fedepthchart.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// The position the depth chart opens with.
extern int lbl_80621678;

// Remembers the position for the next visit.
void cFEDepthchart::OnExit() {
    lbl_80621678 = mUnk140;
}

// Offers the accept button only where it does something.
void cFEDepthchart::Update() {
    cFEMenuScreen::Update();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (mUnk1CC == -1 && mUnk198[mUnk140])
        navBar->Remove(0);
    else
        navBar->AddAccept();
}

// Goes one step on.
bool cFEDepthchart::OnAccept(int pad) {
    Unk80457010(1, 1);
    return true;
}

// Goes one step back. Without a picked player the screen is left, and it starts at the first
// position next time.
bool cFEDepthchart::OnBack(int pad) {
    if (mUnk1CC == -1)
        mUnk140 = 0;
    Unk80457010(2, 1);
    return true;
}

// Shows the given team from its first player on.
void cFEDepthchart::Unk230(int value, int team) {
    Unk80456D6C(team);
    cFEGridGroup* grid = mLeftOverlay->Get("PLAYERGRID", true)->AsGridGroup();
    if (grid->mVisible)
        grid->SetRow(0);
}

// The position in the field that a row of the chart stands for.
int cFEDepthchart::GetPositionOfRow(int row) {
    switch (row) {
    case 0:
        return POSITION_LEFT_FIELD;
    case 1:
        return POSITION_CENTER_FIELD;
    case 2:
        return POSITION_RIGHT_FIELD;
    case 3:
        return POSITION_SHORTSTOP;
    case 4:
        return POSITION_SECOND_BASE;
    case 5:
        return POSITION_THIRD_BASE;
    case 6:
        return POSITION_PITCHER;
    case 7:
        return POSITION_FIRST_BASE;
    case 8:
        return POSITION_CATCHER;
    case 9:
        return POSITION_RELIEVER;
    default:
        return NUM_RATED_POSITIONS;
    }
}
