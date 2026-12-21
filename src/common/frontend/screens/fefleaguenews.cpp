#include "common/frontend/screens/fefleaguenews.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEFLeagueNews::cFEFLeagueNews(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk16C = 0;
    mUnk208 = 0;
    mUnk20C = 0;
    mUnk210 = 1;
}

// Has nothing of its own to find in the layout.
void cFEFLeagueNews::Init() {
    cFEMenuScreen::Init();
}

// Left turns back to the page before.
bool cFEFLeagueNews::OnLeft(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// Left was let go: stops turning pages back.
bool cFEFLeagueNews::OnLeftReleased(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Right turns on to the next page.
bool cFEFLeagueNews::OnRight(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// Right was let go: stops turning pages on.
bool cFEFLeagueNews::OnRightReleased(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Goes on to the next screen.
bool cFEFLeagueNews::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the button alone.
bool cFEFLeagueNews::OnAccept(int pad) {
    return false;
}

// Leaves the name alone: the layout decides.
void cFEFLeagueNews::GetNextScreen(char* name) {}
