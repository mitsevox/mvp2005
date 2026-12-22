#include "common/frontend/screens/fefinances.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFEFinances::cFEFinances(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFEFinances::~cFEFinances() {}

// Has nothing of its own to do each frame.
void cFEFinances::Update() {
    cFEMenuScreen::Update();
}

// Moves up in the menu.
bool cFEFinances::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFinances::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFinances::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFinances::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer runs command 1 of the navigation bar.
bool cFEFinances::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(1, 0);
    return true;
}
