#include "common/frontend/screens/fefsuspendedlist.h"

#include "common/frontend/fegridgroup.h"

// Has no state of its own.
cFEFSuspendedList::cFEFSuspendedList(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Moves up in the list of players.
bool cFEFSuspendedList::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFSuspendedList::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFSuspendedList::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFSuspendedList::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}
