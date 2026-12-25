#include "common/frontend/screens/fefretirement.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"

// Finds the screen's list and the two overlays that describe a player.
void cFEFRetirement::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mBatPitchStats = cFEManager::Get()->GetScreen("BATPITCHSTATS");
}

// Notes that the screen is gone, for the pages of the bar with the details.
void cFEFRetirement::OnExit() {
    cFEMenuScreen::OnExit();
    cFESettings::Get()->mData.mIsRetirement = 0;
}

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

// The pointer picks a player and opens the player's card.
bool cFEFRetirement::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        mCell->SetRow(column);
        OnNavBar(2, GetId());
    }
    return false;
}
