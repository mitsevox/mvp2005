#include "common/frontend/screens/festandings.h"

#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEStandings::cFEStandings(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeamSpin = 0;
    mTeamList = 0;
    mCell = 0;
    mFranchiseGroup = 0;
    mUnk14C = 0;
    mUnk150 = 1;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
}

// Another group of teams was chosen: lists its standings.
void cFEStandings::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin)
        UpdateStandings();
}

// Nothing to do.
void cFEStandings::OnGridMove(cFEGridGroup* grid) {}

// Turns the group of teams back.
bool cFEStandings::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the group of teams back.
bool cFEStandings::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the group of teams on.
bool cFEStandings::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the group of teams on.
bool cFEStandings::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}
