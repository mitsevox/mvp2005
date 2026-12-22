#include "common/frontend/screens/fetrophyroom.h"

#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFETrophyRoom::cFETrophyRoom(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mTrophySpin = 0;
    mTrophyList = 0;
    mDescription = 0;
    mTrophyShape = 0;
    mHistory = 0;
    mTotal = 0;
}

// Left turns back the trophy.
bool cFETrophyRoom::OnLeft(int pad) {
    mTrophySpin->OnPrevious(true);
    return true;
}

// Left was let go: stops turning back the trophy.
bool cFETrophyRoom::OnLeftReleased(int pad) {
    mTrophySpin->OnPreviousReleased();
    return true;
}

// Right turns on the trophy.
bool cFETrophyRoom::OnRight(int pad) {
    mTrophySpin->OnNext(true);
    return true;
}

// Right was let go: stops turning on the trophy.
bool cFETrophyRoom::OnRightReleased(int pad) {
    mTrophySpin->OnNextReleased();
    return true;
}
