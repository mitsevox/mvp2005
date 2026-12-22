#include "common/frontend/screens/ferostermanage.h"

#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFERosterManage::cFERosterManage(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk19C = 0;
}

// Has nothing of its own to find in the layout.
void cFERosterManage::Init() {
    cFEMenuScreen::Init();
}

// Runs the selected entry of the menu.
bool cFERosterManage::OnAccept(int pad) {
    RunSelected();
    return true;
}

// Moves up in the menu.
bool cFERosterManage::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFERosterManage::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFERosterManage::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFERosterManage::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer runs the entry.
bool cFERosterManage::OnPointer(cFEElement* element, int row, int column, int value) {
    return RunSelected();
}

// The selection in the menu is lit only while the screen has the controller.
void cFERosterManage::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}
