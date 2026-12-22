#include "common/frontend/screens/femvprewards.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEMvpRewards::cFEMvpRewards(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mCell = 0;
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
