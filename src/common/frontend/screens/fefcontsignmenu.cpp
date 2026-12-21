#include "common/frontend/screens/fefcontsignmenu.h"

#include "common/frontend/fegridgroup.h"

// Has no state of its own.
cFEFContSignMenu::cFEFContSignMenu(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Moves up in the menu.
bool cFEFContSignMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFContSignMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFContSignMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFContSignMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFContSignMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}
