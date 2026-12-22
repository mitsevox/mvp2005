#include "common/frontend/screens/femvprewards.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFEMvpRewards::cFEMvpRewards(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mCell = 0;
}

// Leaves the screen.
bool cFEMvpRewards::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// The list runs from left to right: up moves left in it.
bool cFEMvpRewards::OnUp(int pad) {
    mCell->OnLeft();
    return true;
}

// Up was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnUpReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves left in the list of rewards.
bool cFEMvpRewards::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// The list runs from left to right: down moves right in it.
bool cFEMvpRewards::OnDown(int pad) {
    mCell->OnRight();
    return true;
}

// Down was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnDownReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// Moves right in the list of rewards.
bool cFEMvpRewards::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}
// The pointer works like the accept button.
bool cFEMvpRewards::OnPointer(cFEElement* element, int row, int column, int value) {
    OnAccept(GetId());
    return true;
}

// Shows the mark for an open reward only on the column that is selected.
void cFEMvpRewards::Unk240() {
    int column = mCell->GetColumn();
    if (mUnk13C != column) {
        mUnk13C = column;
        for (int i = 1; i <= 4; i++)
            mCell->GetCell(0, i)->Get("UNLOCKED", true)->SetVisible(i == mUnk13C);
    }
}
