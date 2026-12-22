#include "common/frontend/screens/feposranking.h"

#include "common/frontend/fetext.h"
#include "unk/audio.h"

// Fills the list of positions, 1 for the pitcher to 9 for the right fielder.
void cFEPosRanking::Init() {
    cFEMenuScreen::Init();
    Get("POSITIONNAME", true)->AsTextList()->Clear();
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

// Makes one of the two lists the one in use and lights it.
void cFEPosRanking::SetActiveList(int list) {
    mActiveList = list;
    LightActiveList();
}

// Ranks the players at another position, unless it is -1, and brings the rest of the screen up to
// date.
void cFEPosRanking::Refresh(int position) {
    if (position != -1)
        Unk80458BA4(position);
    Unk8045AB6C();
    Unk8045AC2C();
    LightActiveList();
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

// Does nothing.
void cFEPosRanking::Unk80459224() {}

// Goes over to the other list.
bool cFEPosRanking::OnLeft(int pad) {
    FrontendAudio::Get()->Play(155);
    mActiveList = GetOtherList(mActiveList);
    Refresh(-1);
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnLeftReleased(int pad) {
    return true;
}

// Goes over to the other list.
bool cFEPosRanking::OnRight(int pad) {
    FrontendAudio::Get()->Play(156);
    mActiveList = GetOtherList(mActiveList);
    Refresh(-1);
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

// Whether the bar shows a player on its left side.
bool cFEPosRanking::HasPlayer1() {
    if (mPlayerInfoBar->GetPlayer1())
        return true;
    return false;
}

// Whether the bar shows a player on its right side.
bool cFEPosRanking::HasPlayer2() {
    if (mPlayerInfoBar->GetPlayer2())
        return true;
    return false;
}

// Moves the list in use on by itself where it can.
bool cFEPosRanking::StepActiveGrid() {
    if (!mActiveList)
        return HasPlayer1();
    if (mActiveList == 1)
        return HasPlayer2();
    return false;
}

// The other one of the two lists.
int cFEPosRanking::GetOtherList(int list) {
    return list != 1;
}
