#include "common/frontend/screens/fetradeblock.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Leaves the screen, or runs one of the four commands for the selected player.
void cFETradeBlock::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
        Unk804A90C8();
        break;
    case 2:
        Unk804A9228();
        break;
    case 3:
        Unk804A8CE8();
        break;
    case 4:
        ShowSide();
        break;
    }
}

// Another player was selected: shows the player.
void cFETradeBlock::OnGridMove(cFEGridGroup* grid) {
    Unk804A8750();
    UpdateNavBar();
}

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

// Only the side of the list that is used now keeps its player in the bar.
void cFETradeBlock::ShowSide() {
    if (GetActiveGrid() == mTeam)
        mPlayerInfoBar->SetPlayer2(0);
    else
        mPlayerInfoBar->SetPlayer1(0);
    UpdateNavBar();
}

// Closes both sides of the player information bar.
void cFETradeBlock::ClosePlayerInfo() {
    mPlayerInfoBar->SetPlayer2(0);
    mPlayerInfoBar->SetPlayer1(0);
    UpdateNavBar();
}

// The answer to the question whether to put the player on the block.
void cFETradeBlock::OnAddAnswer(int choice, cFEMenuScreen* owner) {
    cFETradeBlock* screen = (cFETradeBlock*)owner;
    if (choice == 1)
        screen->Unk804A8B9C();
}

// The answer to the question whether to take the player off the block.
void cFETradeBlock::OnRemoveAnswer(int choice, cFEMenuScreen* owner) {
    cFETradeBlock* screen = (cFETradeBlock*)owner;
    if (choice == 1)
        screen->Unk804A8C1C();
}
