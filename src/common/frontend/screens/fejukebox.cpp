#include "common/frontend/screens/fejukebox.h"

#include "common/frontend/fegridgroup.h"

// Finds the list of songs in the layout.
void cFEJukebox::Init() {
    cFEMenuScreen::Init();
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    mCell = grid;
    grid->Unk348(true);
}

// Up was let go: the list of songs stops scrolling.
bool cFEJukebox::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Down was let go: the list of songs stops scrolling.
bool cFEJukebox::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}
