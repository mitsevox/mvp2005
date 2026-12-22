#include "common/frontend/screens/feseriessummary.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFESeriesSummary::cFESeriesSummary(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mTeamsGrid = 0;
}

// Finds both lists in the layout. The list at the left makes no sound of its own, for it moves with
// the other one.
void cFESeriesSummary::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mTeamsGrid = Get("LHSGRID", true)->AsGridGroup();
    mTeamsGrid->SetSoundEnabled(false);
}

// Leaves the screen.
bool cFESeriesSummary::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in both lists.
bool cFESeriesSummary::OnUp(int pad) {
    mCell->OnUp();
    mTeamsGrid->OnUp();
    return true;
}

// Up was let go: both lists stop scrolling.
bool cFESeriesSummary::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    mTeamsGrid->OnUpReleased();
    return true;
}

// Moves down in both lists.
bool cFESeriesSummary::OnDown(int pad) {
    mCell->OnDown();
    mTeamsGrid->OnDown();
    return true;
}

// Down was let go: both lists stop scrolling.
bool cFESeriesSummary::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    mTeamsGrid->OnDownReleased();
    return true;
}
