#include "common/frontend/screens/feposranking.h"

#include "common/frontend/fetext.h"

// Fills the list of positions, 1 for the pitcher to 9 for the right fielder.
void cFEPosRanking::Init() {
    cFEMenuScreen::Init();
    Get("POSITIONNAME", true)->AsTextList()->GetItems()->Clear();
    Get("POSITIONNAME", true)->AsTextList()->Add(3701, 1);
    Get("POSITIONNAME", true)->AsTextList()->Add(3702, 2);
    Get("POSITIONNAME", true)->AsTextList()->Add(3703, 3);
    Get("POSITIONNAME", true)->AsTextList()->Add(3704, 4);
    Get("POSITIONNAME", true)->AsTextList()->Add(3705, 5);
    Get("POSITIONNAME", true)->AsTextList()->Add(3706, 6);
    Get("POSITIONNAME", true)->AsTextList()->Add(3707, 7);
    Get("POSITIONNAME", true)->AsTextList()->Add(3708, 8);
    Get("POSITIONNAME", true)->AsTextList()->Add(3709, 9);
}

// Has nothing of its own to do each frame.
void cFEPosRanking::Update() {
    cFEMenuScreen::Update();
}

// Nothing to do when a choice is turned.
void cFEPosRanking::OnSpin(cFESpinGroup* spin, bool next) {}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnBack(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnAccept(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnLeftReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnRightReleased(int pad) {
    return true;
}

// Leaves the button alone.
bool cFEPosRanking::OnPrevious2(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnPrevious2Released(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnNext2(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnNext2Released(int pad) {
    return false;
}
