#include "common/frontend/screens/feuserprofselect.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEUserProfSelect::cFEUserProfSelect(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mProfiles = 0;
    mInfo = 0;
    mUnk13C = 0;
}

// Moves up in the list of profiles.
bool cFEUserProfSelect::OnUp(int pad) {
    mProfiles->OnUp();
    return true;
}

// Up was let go: the list of profiles stops scrolling.
bool cFEUserProfSelect::OnUpReleased(int pad) {
    mProfiles->OnUpReleased();
    return true;
}

// Moves down in the list of profiles.
bool cFEUserProfSelect::OnDown(int pad) {
    mProfiles->OnDown();
    return true;
}

// Down was let go: the list of profiles stops scrolling.
bool cFEUserProfSelect::OnDownReleased(int pad) {
    mProfiles->OnDownReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfSelect::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}
