#include "common/frontend/screens/fefsuspendedlist.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"

// Has no state of its own.
cFEFSuspendedList::cFEFSuspendedList(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Shows the suspended players of another team.
void cFEFSuspendedList::Unk230(int value, int value2) {
    mTeam = value2;
    UpdateList();
    ShowSelectedPlayer();
    UpdateNavBar();
}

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

// Another player was selected: shows the card.
void cFEFSuspendedList::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Offers to close the player information bar while it is open, else to open it if there is a
// player.
void cFEFSuspendedList::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    if (mPlayerInfoBar->mVisible) {
        mNavBar->Add(3, 14242, 2);
    } else if (mUnk138[0]) {
        mNavBar->Add(3, 6703, 1);
    } else {
        mNavBar->Remove(3);
    }
}
