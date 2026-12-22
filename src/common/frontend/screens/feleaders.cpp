#include "common/frontend/screens/feleaders.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFELeaders::cFELeaders(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mUnk138 = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mUnk144 = 0;
    mUnk148 = 0;
    mUnk14C = 1;
    mCategorySpin = 0;
    mLeagueSpin = 0;
    mStatList = 0;
    mLeagueList = 0;
    mFranchiseGrid = 0;
    mNavBar = 0;
    mUnk168 = 0;
    mUnk16C = 0;
    mUnk170 = 0;
    mPlayerInfoBar = 0;
    mUnk380 = 0;
}

// Whether a statistic is the one at this place in the list.
bool cFELeaders::IsStat(int index, int stat) {
    return GetIndexOfStat(stat) == index;
}

// Lists the leaders in the statistic of the selected column.
void cFELeaders::ShowSelected(int value) {
    ShowLeaders(mFranchiseGrid->GetColumn(), value);
}

// Moves left in the list of players, unless the player information bar is up.
bool cFELeaders::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mFranchiseGrid->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFELeaders::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mFranchiseGrid->OnLeftReleased();
    return true;
}

// Moves right in the list of players, unless the player information bar is up.
bool cFELeaders::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mFranchiseGrid->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFELeaders::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mFranchiseGrid->OnRightReleased();
    return true;
}

// Moves up in the list of players.
bool cFELeaders::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFELeaders::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFELeaders::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFELeaders::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// Turns back the league, unless the player information bar is up.
bool cFELeaders::OnPrevious(int pad) {
    if (!mPlayerInfoBar->mVisible && mUnk134 != 1)
        mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning back the league.
bool cFELeaders::OnPreviousReleased(int pad) {
    if (!mPlayerInfoBar->mVisible && mUnk134 != 1)
        mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns on the league, unless the player information bar is up.
bool cFELeaders::OnNext(int pad) {
    if (!mPlayerInfoBar->mVisible && mUnk134 != 1)
        mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning on the league.
bool cFELeaders::OnNextReleased(int pad) {
    if (!mPlayerInfoBar->mVisible && mUnk134 != 1)
        mLeagueSpin->OnNextReleased();
    return true;
}

// Turns back the kind of statistic, unless the player information bar is up.
bool cFELeaders::OnPrevious2(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning back the kind of statistic.
bool cFELeaders::OnPrevious2Released(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnPreviousReleased();
    return true;
}

// Turns on the kind of statistic, unless the player information bar is up.
bool cFELeaders::OnNext2(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnNext(true);
    return true;
}

// Stops turning on the kind of statistic.
bool cFELeaders::OnNext2Released(int pad) {
    if (!mPlayerInfoBar->mVisible)
        mCategorySpin->OnNextReleased();
    return true;
}

// The pointer picks a player and opens the player's card.
bool cFELeaders::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mFranchiseGrid) {
        mFranchiseGrid->SetRow(column);
        OnNavBar(2, GetId());
    }
    return false;
}

// The place of a statistic in the list; the first one for any that is not there.
int cFELeaders::GetIndexOfStat(int stat) {
    switch (stat) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    case 8:
        return 8;
    case 9:
        return 9;
    default:
        return 0;
    }
}
