#include "common/frontend/screens/fetradeblock.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/playerlists.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fetbplayerinfo.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts without a team.
cFETradeBlock::cFETradeBlock(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(0),
      mPlayerInfoBar(0), mPlayerCard(0), mTeam(0), mBlock(0), mTeamKey(0), mActiveGrid(0) {}

// Finds the parts of the screen and shows the user's team. When an email brought the user here, it
// asks at once whether to offer the player that the email is about, unless the player is on the
// block already or the block is full.
void cFETradeBlock::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerCard = (cFETbPlayerInfo*)cFEManager::Get()->GetScreen("TBPLAYERINFO");
    mTeam = Get("TEAM", true)->AsGroup()->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
    mBlock = Get("BLOCK", true)->AsGroup()->GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, true, false);
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mActiveGrid = mTeam;
    SetTeam(cFESettings::Get()->mData.GetLevelTeam());
    SetActiveGrid(mActiveGrid);
    if (cFESettings::Get()->mData.mUnk590) {
        int player = cFESettings::Get()->mData.mUnk594;
        if (!IsOffered(GetTeam(), player)
            && gDatabase->CountTradeBlock(GetTeam()) < MAX_OFFERED) {
            for (unsigned int i = 0; i < mPlayers.GetCount(); ++i) {
                if (mPlayers[i] == player) {
                    mTeam->SetRow(i);
                    break;
                }
            }
            OnNavBar(COMMAND_ADD, -1);
        }
    }
}

// Leaves the screen, or runs one of the four commands for the selected player.
void cFETradeBlock::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ADD:
        AskAdd();
        break;
    case COMMAND_REMOVE:
        AskRemove();
        break;
    case COMMAND_SHOW_INFO:
        ShowInfo();
        break;
    case COMMAND_HIDE_INFO:
        ShowSide();
        break;
    }
}

// Another player was selected: shows the player.
void cFETradeBlock::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
    UpdateNavBar();
}

// A press on one of the lists makes it the one in use.
bool cFETradeBlock::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mTeam || element == mBlock)
        SetActiveGrid((cFEGridGroup*)element);
    return false;
}

// Shows the trade block of another team.
void cFETradeBlock::OnTopBarChange(int value, int value2) {
    SetTeam(value2);
}

// Nothing to do.
void cFETradeBlock::OnEndFrame() {}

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
    ShowSelectedPlayer();
    UpdateNavBar();
}

// The team whose trade block is shown.
int cFETradeBlock::GetTeam() {
    return mTeamKey;
}

// Lights the given list and makes it the one in use.
void cFETradeBlock::SetActiveGrid(cFEGridGroup* grid) {
    mActiveGrid = grid;
    mTeam->SetHighlighted(grid == mTeam);
    mBlock->SetHighlighted(mActiveGrid == mBlock);
    mPlayerInfoBar->SelectSide(grid == mTeam, false);
    OnGridMove(grid);
    UpdateNavBar();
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

// Fills the list of the players of the team with their position, name and overall rating.
void cFETradeBlock::UpdateTeam() {
    unsigned int i = 0;
    unsigned int team = GetTeam();
    cDatabaseTableManager* tables = gDatabase;
    char text[100];
    unsigned short name[100];

    mPlayers.Clear();
    ListTeamPlayers(&mPlayers, team);
    SortByPosition(&mPlayers, 0);
    bool isHighlighted = mTeam->mHighlighted;
    mTeam->SetRowCount(mPlayers.GetCount(), false);
    mTeam->Init();
    for (; i < mPlayers.GetCount(); ++i) {
        unsigned int player = mPlayers[i];
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mTeam->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mTeam->SetCellText(i, 1, name, FEELEMENT_TEXT);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", overall);
        mTeam->SetCellText(i, 2, text, FEELEMENT_TEXT);
    }
    mTeam->SetHighlighted(true);
    mTeam->SetColumn(1);
    MarkOfferedPlayers();
    mTeam->SetHighlighted(isHighlighted);
    if (mPlayerInfoBar->GetPlayer2())
        mPlayerInfoBar->SetPlayer2(mPlayers[mTeam->GetRow()]);
}

// Fills the list of the players on offer with their position, name and overall rating.
void cFETradeBlock::UpdateBlock() {
    unsigned int team = GetTeam();
    cDatabaseTableManager* tables = gDatabase;
    char text[100];
    unsigned short name[100];

    bool isHighlighted = mBlock->mHighlighted;
    unsigned int count = tables->CountTradeBlock(team);
    mBlock->SetRowCount(count, false);
    mBlock->Init();
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = tables->GetTradeBlockPlayer(team, i);
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mBlock->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mBlock->SetCellText(i, 1, name, FEELEMENT_TEXT);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", overall);
        mBlock->SetCellText(i, 2, text, FEELEMENT_TEXT);
    }
    mBlock->SetHighlighted(true);
    mBlock->SetColumn(1);
    mBlock->SetHighlighted(isHighlighted);
    if (mPlayerInfoBar->GetPlayer1()) {
        unsigned int row = mBlock->GetRow();
        if (row < tables->CountTradeBlock(team))
            mPlayerInfoBar->SetPlayer1(tables->GetTradeBlockPlayer(team, row));
        else
            mPlayerInfoBar->SetPlayer1(0);
    }
}

// Marks the players of the team who are on offer.
void cFETradeBlock::MarkOfferedPlayers() {
    unsigned int team = GetTeam();
    for (unsigned int i = 0; i < mPlayers.GetCount(); ++i) {
        bool isOffered = IsOffered(team, mPlayers[i]);
        mTeam->SetCellSelected(i, 1, isOffered);
    }
}

// Shows the selected player on the card and, if the bar is open on that side, on the bar. The
// selection stays on the column of the names.
void cFETradeBlock::ShowSelectedPlayer() {
    if (mActiveGrid == mTeam) {
        unsigned int player = mPlayers[mActiveGrid->GetRow()];
        if (mPlayerInfoBar->GetPlayer2())
            mPlayerInfoBar->SetPlayer2(player);
        if (!player)
            mPlayerCard->Hide();
        else
            mPlayerCard->ShowPlayer(player, true, ALL_STAT_SPLITS, true, false, 0, false);
        if (mTeam->GetColumn() != 1)
            mTeam->SetColumn(1);
    } else {
        int row = mBlock->GetRow();
        unsigned int team = GetTeam();
        unsigned int player = gDatabase->CountTradeBlock(team)
                                  ? gDatabase->GetTradeBlockPlayer(team, row)
                                  : 0;
        if (mPlayerInfoBar->GetPlayer1())
            mPlayerInfoBar->SetPlayer1(player);
        if (!player)
            mPlayerCard->Hide();
        else
            mPlayerCard->ShowPlayer(player, true, ALL_STAT_SPLITS, true, false, 0, false);
        if (mBlock->GetColumn() != 1)
            mBlock->SetColumn(1);
    }
}

// Offers the buttons that fit the selected player: onto the block while it has room, off the block,
// and the player information.
void cFETradeBlock::UpdateNavBar() {
    unsigned int team = GetTeam();
    mNavBar->Remove(0);
    bool hasPlayers;
    bool isInfoShown;
    if (GetActiveGrid() == mTeam) {
        hasPlayers = mPlayers.GetCount() != 0;
        isInfoShown = mPlayerInfoBar->GetPlayer2() != 0;
        if (hasPlayers) {
            if (IsOffered(team, mPlayers[mTeam->GetRow()]))
                mNavBar->Add(0, 6726, COMMAND_REMOVE);
            else if (gDatabase->CountTradeBlock(team) < MAX_OFFERED)
                mNavBar->Add(0, 6725, COMMAND_ADD);
        }
    } else {
        hasPlayers = gDatabase->CountTradeBlock(team) != 0;
        isInfoShown = mPlayerInfoBar->GetPlayer1() != 0;
        if (hasPlayers)
            mNavBar->Add(0, 6726, COMMAND_REMOVE);
    }
    if (hasPlayers) {
        if (isInfoShown)
            mNavBar->Add(3, 14242, COMMAND_HIDE_INFO);
        else
            mNavBar->Add(3, 6703, COMMAND_SHOW_INFO);
    } else {
        mNavBar->Remove(3);
    }
}

// Puts the selected player of the team on the block.
void cFETradeBlock::AddSelectedPlayer() {
    unsigned int team = GetTeam();
    unsigned int player = mPlayers[mTeam->GetRow()];
    gDatabase->AddToTradeBlock(team, player);
    ClosePlayerInfo();
    MarkOfferedPlayers();
    UpdateBlock();
}

// Takes the selected player of the list in use off the block.
void cFETradeBlock::RemoveSelectedPlayer() {
    cDatabaseTableManager* tables = gDatabase;
    unsigned int team = GetTeam();
    cFEGridGroup* grid = GetActiveGrid();
    unsigned int player;
    if (grid == mBlock)
        player = tables->GetTradeBlockPlayer(team, grid->GetRow());
    else
        player = mPlayers[mTeam->GetRow()];
    tables->RemoveFromTradeBlock(team, player);
    ClosePlayerInfo();
    MarkOfferedPlayers();
    UpdateBlock();
}

// Shows the selected player on the side of the bar that belongs to the list in use. The arrows are
// there when the list has more than one player.
void cFETradeBlock::ShowInfo() {
    cFEGridGroup* grid = GetActiveGrid();
    if (grid == mTeam) {
        unsigned int player = mPlayers[grid->GetRow()];
        mPlayerInfoBar->SelectSide(1, false);
        mPlayerInfoBar->SetPlayer2(player);
        mPlayerInfoBar->ShowArrows(1, mPlayers.GetCount() > 1);
    } else {
        int row = mBlock->GetRow();
        unsigned int team = GetTeam();
        unsigned int player = gDatabase->GetTradeBlockPlayer(team, row);
        mPlayerInfoBar->SelectSide(0, false);
        mPlayerInfoBar->SetPlayer1(player);
        mPlayerInfoBar->ShowArrows(0, gDatabase->CountTradeBlock(team) > 1);
    }
    UpdateNavBar();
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

// Whether a team offers the player.
bool cFETradeBlock::IsOffered(unsigned int team, unsigned int player) {
    cDatabaseTableManager* tables = gDatabase;
    int count = tables->CountTradeBlock(team);
    for (int i = 0; i < count; ++i) {
        if (tables->GetTradeBlockPlayer(team, i) == player)
            return true;
    }
    return false;
}

// Asks whether to put the selected player of the team on the block.
void cFETradeBlock::AskAdd() {
    unsigned short name[100];
    unsigned short text[200];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    FormatPlayerName(name, mPlayers[mTeam->GetRow()], FENAME_INITIAL);
    USTR_sprintf(text, gLocale->GetText(19864), name);
    popup->Set(this, OnAddAnswer, 0, text, 2, -1, 1, gLocale->GetText(1001),
               gLocale->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// The answer to the question whether to put the player on the block.
void cFETradeBlock::OnAddAnswer(int choice, cFEMenuScreen* owner) {
    cFETradeBlock* screen = (cFETradeBlock*)owner;
    if (choice == 1)
        screen->AddSelectedPlayer();
}

// Asks whether to take the selected player of the list in use off the block.
void cFETradeBlock::AskRemove() {
    unsigned short name[100];
    unsigned short text[200];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    cDatabaseTableManager* tables = gDatabase;
    unsigned int team = GetTeam();
    cFEGridGroup* grid = GetActiveGrid();
    unsigned int player;
    if (grid == mBlock)
        player = tables->GetTradeBlockPlayer(team, grid->GetRow());
    else
        player = mPlayers[mTeam->GetRow()];
    FormatPlayerName(name, player, FENAME_INITIAL);
    USTR_sprintf(text, gLocale->GetText(19865), name);
    popup->Set(this, OnRemoveAnswer, 0, text, 2, -1, 1, gLocale->GetText(1001),
               gLocale->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// The answer to the question whether to take the player off the block.
void cFETradeBlock::OnRemoveAnswer(int choice, cFEMenuScreen* owner) {
    cFETradeBlock* screen = (cFETradeBlock*)owner;
    if (choice == 1)
        screen->RemoveSelectedPlayer();
}
