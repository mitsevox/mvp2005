#include "common/frontend/screens/fedailyfinance.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEDailyFinance::cFEDailyFinance(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mUnk138 = 0;
}

// Moves down in the list of amounts.
bool cFEDailyFinance::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEDailyFinance::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEDailyFinance::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEDailyFinance::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
