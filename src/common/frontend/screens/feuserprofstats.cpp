#include "common/frontend/screens/feuserprofstats.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEUserProfStats::cFEUserProfStats(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mStats = 0;
    mSpin = 0;
}

// Moves up in the table of statistics.
bool cFEUserProfStats::OnUp(int pad) {
    mStats->OnUp();
    return true;
}

// Up was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnUpReleased(int pad) {
    mStats->OnUpReleased();
    return true;
}

// Moves down in the table of statistics.
bool cFEUserProfStats::OnDown(int pad) {
    mStats->OnDown();
    return true;
}

// Down was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnDownReleased(int pad) {
    mStats->OnDownReleased();
    return true;
}

// Moves left in the table of statistics.
bool cFEUserProfStats::OnLeft(int pad) {
    mStats->OnLeft();
    return true;
}

// Left was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnLeftReleased(int pad) {
    mStats->OnLeftReleased();
    return true;
}

// Moves right in the table of statistics.
bool cFEUserProfStats::OnRight(int pad) {
    mStats->OnRight();
    return true;
}

// Right was let go: the table of statistics stops scrolling.
bool cFEUserProfStats::OnRightReleased(int pad) {
    mStats->OnRightReleased();
    return true;
}
