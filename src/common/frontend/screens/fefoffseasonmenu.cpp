#include "common/frontend/screens/fefoffseasonmenu.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFOffSeasonMenu::cFEFOffSeasonMenu(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mAutoComplete = 0;
}

// Has nothing of its own to do each frame.
void cFEFOffSeasonMenu::Update() {
    cFEMenuScreen::Update();
}

// Moves up in the menu.
bool cFEFOffSeasonMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOffSeasonMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFOffSeasonMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOffSeasonMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFOffSeasonMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFOffSeasonMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}
