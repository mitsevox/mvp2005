#include "common/frontend/screens/fefretirement.h"

#include "common/frontend/fegridgroup.h"

// Moves up in the list of players.
bool cFEFRetirement::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFRetirement::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFRetirement::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFRetirement::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of players, unless the bar with the player's details covers it.
bool cFEFRetirement::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFEFRetirement::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of players, unless the bar with the player's details covers it.
bool cFEFRetirement::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFEFRetirement::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCell->OnRightReleased();
    return true;
}
