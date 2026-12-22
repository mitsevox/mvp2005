#include "common/frontend/screens/fechampions.h"

#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEChampions::cFEChampions(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mSeriesSpin = 0;
    mSeriesList = 0;
    mTeamNames = 0;
    mLogo = 0;
}

// Turns the series back.
bool cFEChampions::OnPrevious(int pad) {
    mSeriesSpin->OnPrevious(true);
    return true;
}

// Stops turning the series back.
bool cFEChampions::OnPreviousReleased(int pad) {
    mSeriesSpin->OnPreviousReleased();
    return true;
}

// Turns the series on.
bool cFEChampions::OnNext(int pad) {
    mSeriesSpin->OnNext(true);
    return true;
}

// Stops turning the series on.
bool cFEChampions::OnNextReleased(int pad) {
    mSeriesSpin->OnNextReleased();
    return true;
}
