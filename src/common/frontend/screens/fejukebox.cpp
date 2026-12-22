#include "common/frontend/screens/fejukebox.h"

#include "common/frontend/fegridgroup.h"

// Finds the list of songs in the layout.
void cFEJukebox::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mCell->Unk348(true);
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

// Puts the selected song on the list of songs that are played, or takes it off.
void cFEJukebox::ToggleSelectedSong() {
    int row = mCell->GetRow();
    if (row >= 0) {
        ToggleSong(row);
        mCell->SetHighlighted(true);
    }
}

// Always false.
bool cFEJukebox::Unk804E2108(int choice, int screen) {
    return false;
}

// The choice of a song was turned: puts it on the list or takes it off.
void cFEJukebox::OnSpin(cFESpinGroup* spin, bool next) {
    ToggleSelectedSong();
    mChanged = true;
}
