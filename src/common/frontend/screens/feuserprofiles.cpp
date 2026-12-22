#include "common/frontend/screens/feuserprofiles.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEUserProfiles::cFEUserProfiles(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mActions = 0;
    mUnk138 = -1;
    mCell = 0;
    mReplace = 0;
}

// Has nothing of its own to give back.
cFEUserProfiles::~cFEUserProfiles() {}

// Has nothing of its own to do each frame.
void cFEUserProfiles::Update() {
    cFEMenuScreen::Update();
}

// Moves up in the list of profiles while that is open, else in the menu.
bool cFEUserProfiles::OnUp(int pad) {
    if (mCell->mEnabled)
        mCell->OnUp();
    else
        mActions->OnUp();
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFEUserProfiles::OnUpReleased(int pad) {
    if (mCell->mEnabled)
        mCell->OnUpReleased();
    else
        mActions->OnUpReleased();
    return true;
}

// Moves down in the list of profiles while that is open, else in the menu.
bool cFEUserProfiles::OnDown(int pad) {
    if (mCell->mEnabled)
        mCell->OnDown();
    else
        mActions->OnDown();
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFEUserProfiles::OnDownReleased(int pad) {
    if (mCell->mEnabled)
        mCell->OnDownReleased();
    else
        mActions->OnDownReleased();
    return true;
}

// Moves left in the menu.
bool cFEUserProfiles::OnLeft(int pad) {
    mActions->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEUserProfiles::OnLeftReleased(int pad) {
    mActions->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEUserProfiles::OnRight(int pad) {
    mActions->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEUserProfiles::OnRightReleased(int pad) {
    mActions->OnRightReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfiles::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}
