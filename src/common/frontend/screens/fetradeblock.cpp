#include "common/frontend/screens/fetradeblock.h"

#include "common/frontend/fegridgroup.h"

// Shows the trade block of another team.
void cFETradeBlock::Unk230(int value, int value2) {
    SetTeam(value2);
}

// Nothing to do.
void cFETradeBlock::Unk240() {}

// Moves up in the list that is in use.
bool cFETradeBlock::OnUp(int pad) {
    mActiveGrid->OnUp();
    return false;
}

// Moves down in the list that is in use.
bool cFETradeBlock::OnDown(int pad) {
    mActiveGrid->OnDown();
    return false;
}

// Up was let go: the list that is in use stops scrolling.
bool cFETradeBlock::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return false;
}

// Down was let go: the list that is in use stops scrolling.
bool cFETradeBlock::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return false;
}

// Goes over to the players who are offered.
bool cFETradeBlock::OnLeft(int pad) {
    SetActiveGrid(mBlock);
    return false;
}

// Goes over to the players of the team.
bool cFETradeBlock::OnRight(int pad) {
    SetActiveGrid(mTeam);
    return false;
}

// Leaves the button alone.
bool cFETradeBlock::OnLeftReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFETradeBlock::OnRightReleased(int pad) {
    return false;
}

// Shows the trade block of a team.
void cFETradeBlock::SetTeam(int team) {
    mTeamKey = team;
    UpdateLists();
    Unk804A8750();
    UpdateNavBar();
}

// The team whose trade block is shown.
int cFETradeBlock::GetTeam() {
    return mTeamKey;
}

// The list that is in use.
cFEGridGroup* cFETradeBlock::GetActiveGrid() {
    return mActiveGrid;
}

// Fills both lists.
void cFETradeBlock::UpdateLists() {
    UpdateTeam();
    UpdateBlock();
}
