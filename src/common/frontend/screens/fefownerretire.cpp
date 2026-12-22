#include "common/frontend/screens/fefownerretire.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFOwnerRetire::cFEFOwnerRetire(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFEFOwnerRetire::~cFEFOwnerRetire() {}

// Moves up in the list.
bool cFEFOwnerRetire::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list stops scrolling.
bool cFEFOwnerRetire::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list.
bool cFEFOwnerRetire::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list stops scrolling.
bool cFEFOwnerRetire::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}
