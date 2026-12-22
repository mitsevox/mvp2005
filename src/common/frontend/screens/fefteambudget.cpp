#include "common/frontend/screens/fefteambudget.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"

// Has no state of its own.
cFEFTeamBudget::cFEFTeamBudget(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Offers what can be done with a player, as long as there is one.
void cFEFTeamBudget::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    if (mUnk164[0]) {
        mNavBar->Add(0, 14322, 1);
        mNavBar->Add(3, 6703, 2);
        mNavBar->Add(2, 8218, 4);
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
}

// Has nothing of its own to put away.
void cFEFTeamBudget::OnExit() {
    cFEMenuScreen::OnExit();
}

// Another player was selected: shows the player.
void cFEFTeamBudget::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        if (mPlayerInfoBar->GetPlayer1())
            mPlayerInfoBar->SetPlayer1(mUnk164[mCell->GetRow()]);
        Unk8049DE70();
    }
}

// Moves up in the list of players.
bool cFEFTeamBudget::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFTeamBudget::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer picks a player and opens the player's card.
bool cFEFTeamBudget::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        mCell->SetRow(column);
        OnNavBar(2, 0);
    }
    return false;
}

// Forgets the players of the list.
void cFEFTeamBudget::ClearPlayers() {
    for (int i = 0; i < 29; i++)
        mUnk164[i] = 0;
}

// The selection in the list of players is lit only while the screen has the controller.
void cFEFTeamBudget::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Moves left in the list of players.
bool cFEFTeamBudget::OnLeft(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnLeftReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the list of players.
bool cFEFTeamBudget::OnRight(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnRightReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Turns the league back.
bool cFEFTeamBudget::OnPrevious(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEFTeamBudget::OnPreviousReleased(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEFTeamBudget::OnNext(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEFTeamBudget::OnNextReleased(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}
