#include "common/frontend/screens/fecontrollerselect.h"

#include "common/database/ingamedata/ingamestate.h"

// Both sides are open.
cFEControllerSelect::cFEControllerSelect(const char* name, bool visible, bool enabled, int x, int y,
                                         int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mIsAwayOpen(true),
      mIsHomeOpen(true) {}

// Opens or closes a side.
void cFEControllerSelect::SetSideOpen(int side, bool isOpen) {
    if (side == TEAM_AWAY)
        mIsAwayOpen = isOpen;
    else
        mIsHomeOpen = isOpen;
}

// Whether controllers may go to a side.
int cFEControllerSelect::IsSideOpen(int side) {
    if (side == TEAM_AWAY)
        return mIsAwayOpen;
    return mIsHomeOpen;
}
