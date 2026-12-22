#include "common/frontend/screens/fepointssummary.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEPointsSummary::cFEPointsSummary(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mPoints = 0;
    mInfo = 0;
    mTotals = 0;
}

// Moves up in the list of points and shows what they were given for.
bool cFEPointsSummary::OnUp(int pad) {
    mPoints->OnUp();
    ShowDetails(0);
    return true;
}

// Up was let go: the list of points stops scrolling.
bool cFEPointsSummary::OnUpReleased(int pad) {
    mPoints->OnUpReleased();
    return true;
}

// Moves down in the list of points and shows what they were given for.
bool cFEPointsSummary::OnDown(int pad) {
    mPoints->OnDown();
    ShowDetails(0);
    return true;
}

// Down was let go: the list of points stops scrolling.
bool cFEPointsSummary::OnDownReleased(int pad) {
    mPoints->OnDownReleased();
    return true;
}

// Left was let go: the list below stops scrolling.
bool cFEPointsSummary::OnLeftReleased(int pad) {
    mInfo->OnLeftReleased();
    return false;
}

// Right was let go: the list below stops scrolling.
bool cFEPointsSummary::OnRightReleased(int pad) {
    mInfo->OnRightReleased();
    return false;
}

// The pointer selects a row.
bool cFEPointsSummary::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mPoints) {
        mPoints->SetRow(column);
        return true;
    }
    return false;
}

// Has nothing of its own to do each frame.
void cFEPointsSummary::Update() {
    cFEMenuScreen::Update();
}
