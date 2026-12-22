#include "common/frontend/screens/felineupbatting.h"

#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFELineupBatting::cFELineupBatting(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mUnk138 = 0;
    mCell1 = 0;
    mCell2 = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mLineupList = 0;
    mLeagueList = 0;
    mUnk15C = 0;
    mUnk160 = 0;
    mUnk164 = 0;
    mUnk168 = 0;
    mUnk16C = -1;
    mUnk170 = -1;
    mUnk174 = 0;
    mUnk240 = 0;
    mUnk244 = 0;
    mUnk248 = 1;
}

// Turns the team back.
bool cFELineupBatting::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFELineupBatting::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFELineupBatting::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFELineupBatting::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}
