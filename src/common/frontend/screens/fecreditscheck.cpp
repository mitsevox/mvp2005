#include "common/frontend/screens/fecreditscheck.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFECreditsCheck::cFECreditsCheck(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mScreenTitle = 0;
    mCell = 0;
    mCategorySpin = 0;
    mUnk144 = 0;
    mUnk148 = 0;
    mUnk14C = 0;
    mUnk150 = -1;
}

// Up was let go: the list of credits stops scrolling.
bool cFECreditsCheck::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Down was let go: the list of credits stops scrolling.
bool cFECreditsCheck::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Turns the category back.
bool cFECreditsCheck::OnLeft(int pad) {
    mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning the category back.
bool cFECreditsCheck::OnLeftReleased(int pad) {
    mCategorySpin->OnPreviousReleased();
    return true;
}

// Turns the category on.
bool cFECreditsCheck::OnRight(int pad) {
    mCategorySpin->OnNext(true);
    return true;
}

// Stops turning the category on.
bool cFECreditsCheck::OnRightReleased(int pad) {
    mCategorySpin->OnNextReleased();
    return true;
}
