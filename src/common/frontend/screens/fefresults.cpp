#include "common/frontend/screens/fefresults.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFResults::cFEFResults(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mUnk138 = 0;
}

// Moves left in the menu.
bool cFEFResults::OnLeft(int pad) {
    mResultsOption->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEFResults::OnLeftReleased(int pad) {
    mResultsOption->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEFResults::OnRight(int pad) {
    mResultsOption->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEFResults::OnRightReleased(int pad) {
    mResultsOption->OnRightReleased();
    return true;
}
