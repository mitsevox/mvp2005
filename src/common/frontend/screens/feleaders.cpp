#include "common/frontend/screens/feleaders.h"

#include "common/frontend/fegridgroup.h"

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
    mUnk164 = 0;
    mUnk168 = 0;
    mUnk16C = 0;
    mUnk170 = 0;
    mUnk174 = 0;
    mUnk380 = 0;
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
