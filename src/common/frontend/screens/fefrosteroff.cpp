#include "common/frontend/screens/fefrosteroff.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"

// Has no state of its own.
cFEFRosterOff::cFEFRosterOff(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Moves up in the menu.
bool cFEFRosterOff::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFRosterOff::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFRosterOff::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFRosterOff::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFRosterOff::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

// Runs the command of the selected row.
bool cFEFRosterOff::OnAccept(int pad) {
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}
