#include "common/frontend/screens/fefoptions.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFOptions::cFEFOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Moves down in the menu.
bool cFEFOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// A pick with the pointer works like the accept button.
bool cFEFOptions::OnPointer(cFEElement* element, int row, int column, int value) {
    OnAccept(0);
    return true;
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFOptions::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}
