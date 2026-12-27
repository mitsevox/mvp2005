#include "common/frontend/screens/feffarmteam.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/playerlists.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

#include <stdio.h>

// Starts with two empty lists.
cFEFFarmTeam::cFEFFarmTeam(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFFarmTeam::Init() {
    cFEMenuScreen::Init();
}

// Shows the lists of the user's club, or of any team outside a franchise.
void cFEFFarmTeam::OnEnter() {
    cFEMenuScreen::OnEnter();
    bool isFranchise = cFESettings::Get()->IsFranchise();
    if (isFranchise)
        ((cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR"))->ShowTeam();
    mActiveGrid = Get("ACTIVEGRID", true)->AsGridGroup();
    mInactiveGrid = Get("INACTIVEGRID", true)->AsGridGroup();
    mSelectedGrid = mInactiveGrid;
    mTeamSpin = Get("TEAMSG", true)->AsSpinGroup();
    mTeamLogos = mTeamSpin->GetType(FEELEMENT_SHAPE_LIST, true)->AsShapeList();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mTeamLogos->SetExtraTeams(false);
    mTeamSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetExtraTeams(false);
    SetActiveGrid(mSelectedGrid);
    mNavBar->Attach(this);
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, true, false);
    mCanChangeTeam = isFranchise ? false : true;
    mTeamSpin->SetVisible(mCanChangeTeam);
    unsigned int team;
    if (mCanChangeTeam) {
        team = cFESettings::GetTeamKey(mTeamLogos->GetIndex());
    } else {
        cDatabaseTableManager* tables = gDatabase;
        team = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, tables->GetLabelRowWord(0));
    }
    mTeam = team;
    mTeamLogos->SetIndex(cFESettings::FindTeam(mTeam));
    mPicked = PICKED_NONE;
    mActiveGrid->SetHighlighted(false);
    mInactiveGrid->SetHighlighted(false);
    mSelectedGrid->SetHighlighted(true);
    UpdateLists();
    UpdateNavBar();
}

// Another team was chosen: shows its lists.
void cFEFFarmTeam::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        mPicked = PICKED_NONE;
        mTeam = cFESettings::GetTeamKey(mTeamLogos->GetIndex());
        UpdateLists();
    }
}

// Another player was selected: an open player information bar follows.
void cFEFFarmTeam::OnGridMove(cFEGridGroup* grid) {
    if (grid == mInactiveGrid && mPlayerInfoBar->GetPlayer1())
        mPlayerInfoBar->SetPlayer1(mInactivePlayers[grid->GetRow()]);
    else if (mSelectedGrid == mActiveGrid && mPlayerInfoBar->GetPlayer2())
        mPlayerInfoBar->SetPlayer2(mActivePlayers[grid->GetRow()]);
}

// Keeps the selection on the second column, and has the navigation bar follow it.
void cFEFFarmTeam::OnEndFrame() {
    if (mSelectedGrid->GetRowCount() > 0 && mSelectedGrid->GetColumn() != 1)
        mSelectedGrid->SetColumn(1);
    UpdateNavBar();
}

// Goes on to the next screen.
bool cFEFFarmTeam::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves the selected player to the other list, unless the player information bar is up.
bool cFEFFarmTeam::OnAccept(int pad) {
    if (!IsPlayerInfoShown()) {
        MoveSelectedPlayer();
        return true;
    }
    return false;
}

// Goes over to the inactive list.
bool cFEFFarmTeam::OnLeft(int pad) {
    if (mSelectedGrid != mInactiveGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mInactiveGrid);
    return false;
}

// Leaves the button alone.
bool cFEFFarmTeam::OnLeftReleased(int pad) {
    return false;
}

// Goes over to the active list.
bool cFEFFarmTeam::OnRight(int pad) {
    if (mSelectedGrid != mActiveGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mActiveGrid);
    return false;
}

// Leaves the button alone.
bool cFEFFarmTeam::OnRightReleased(int pad) {
    return false;
}

// Moves up in the list that is in use.
bool cFEFFarmTeam::OnUp(int pad) {
    mSelectedGrid->OnUp();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFFarmTeam::OnUpReleased(int pad) {
    mSelectedGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use.
bool cFEFFarmTeam::OnDown(int pad) {
    mSelectedGrid->OnDown();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFFarmTeam::OnDownReleased(int pad) {
    mSelectedGrid->OnDownReleased();
    return true;
}

// Turns back the team, when there is more than one.
bool cFEFFarmTeam::OnPrevious(int pad) {
    if (mCanChangeTeam)
        mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning back the team.
bool cFEFFarmTeam::OnPreviousReleased(int pad) {
    if (mCanChangeTeam)
        mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns on the team, when there is more than one.
bool cFEFFarmTeam::OnNext(int pad) {
    if (mCanChangeTeam)
        mTeamSpin->OnNext(true);
    return true;
}

// Stops turning on the team.
bool cFEFFarmTeam::OnNextReleased(int pad) {
    if (mCanChangeTeam)
        mTeamSpin->OnNextReleased();
    return true;
}

// The first press picks the selected player, and a press on the same player drops the pick again.
// With a player picked in one list, a press in the other list swaps the two, or says why not.
void cFEFFarmTeam::MoveSelectedPlayer() {
    if (!mSelectedGrid->GetRowCount())
        return;
    if (mSelectedGrid == mActiveGrid && mInactiveGrid->GetRowCount() <= 0) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->Set(this, OnMessageClosed, MayNotLeave, 14952, 1, -1, 1, 9950, 0, 0, 0, 0, false);
        popup->Open();
        return;
    }
    FrontendAudio::Get()->Play(163);
    mSelectedGrid->SetHighlighted(false);
    switch (mPicked) {
    case PICKED_NONE:
        if (mSelectedGrid == mActiveGrid) {
            mPicked = PICKED_ACTIVE;
            mPickedRow = mSelectedGrid->GetRow();
            mSelectedGrid->SetCellSelected(mPickedRow, 1, true);
        } else {
            mPicked = PICKED_INACTIVE;
            mPickedRow = mSelectedGrid->GetRow();
            mSelectedGrid->SetCellSelected(mPickedRow, 1, true);
        }
        break;
    case PICKED_ACTIVE:
        if (mSelectedGrid == mActiveGrid) {
            mSelectedGrid->SetCellSelected(mPickedRow, 1, false);
            if (mSelectedGrid->GetRow() == mPickedRow) {
                mPicked = PICKED_NONE;
            } else {
                mPickedRow = mSelectedGrid->GetRow();
                mSelectedGrid->SetCellSelected(mPickedRow, 1, true);
            }
        } else {
            const unsigned short* reason = 0;
            if (mInactiveGrid->GetRowCount() > 0) {
                unsigned int active = mActivePlayers[mPickedRow];
                unsigned int inactive = mInactivePlayers[mInactiveGrid->GetRow()];
                if (!SwapPlayers(active, inactive, &reason)) {
                    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
                    popup->Set(this, OnMessageClosed, MayNotLeave, reason, 1, -1, 1,
                               gLocale->GetText(9950), 0, 0, 0, 0, false);
                    popup->Open();
                    return;
                }
            }
        }
        break;
    case PICKED_INACTIVE:
        if (mSelectedGrid == mInactiveGrid) {
            mSelectedGrid->SetCellSelected(mPickedRow, 1, false);
            if (mSelectedGrid->GetRow() == mPickedRow) {
                mPicked = PICKED_NONE;
            } else {
                mPickedRow = mSelectedGrid->GetRow();
                mSelectedGrid->SetCellSelected(mPickedRow, 1, true);
            }
        } else {
            const unsigned short* reason = 0;
            if (mActiveGrid->GetRowCount() > 0) {
                unsigned int active = mActivePlayers[mActiveGrid->GetRow()];
                unsigned int inactive = mInactivePlayers[mPickedRow];
                if (!SwapPlayers(active, inactive, &reason)) {
                    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
                    popup->Set(this, OnMessageClosed, MayNotLeave, reason, 1, -1, 1,
                               gLocale->GetText(9950), 0, 0, 0, 0, false);
                    popup->Open();
                    return;
                }
            }
        }
        break;
    default:
        return;
    }
    mActiveGrid->SetHighlighted(true);
    mInactiveGrid->SetHighlighted(true);
    mActiveGrid->SetHighlighted(false);
    mInactiveGrid->SetHighlighted(false);
    mSelectedGrid->SetHighlighted(true);
}

// Opens or closes the selected player's side of the player information bar. The team can only be
// changed while the bar is closed.
bool cFEFFarmTeam::OnButton3(int pad) {
    if (mSelectedGrid->GetRowCount()) {
        FrontendAudio::Get()->Play(163);
        int row = mSelectedGrid->GetRow();
        if (mSelectedGrid == mActiveGrid) {
            if (IsSelectedInfoShown()) {
                mPlayerInfoBar->SetPlayer2(0);
            } else {
                mPlayerInfoBar->SetPlayer2(mActivePlayers[row]);
                mPlayerInfoBar->SelectSide(1, false);
                mPlayerInfoBar->ShowArrows(1, mActivePlayers.GetCount() > 1);
            }
        } else {
            if (IsSelectedInfoShown()) {
                mPlayerInfoBar->SetPlayer1(0);
            } else {
                mPlayerInfoBar->SetPlayer1(mInactivePlayers[row]);
                mPlayerInfoBar->SelectSide(0, false);
                mPlayerInfoBar->ShowArrows(0, mInactivePlayers.GetCount() > 1);
            }
        }
        UpdateNavBar();
        mTeamSpin->SetEnabled(!IsPlayerInfoShown());
    }
    return false;
}

// Does nothing: players cannot be swapped here.
int cFEFFarmTeam::SwapPlayers(unsigned int active, unsigned int inactive,
                              const unsigned short** reason) {
    return 0;
}

// Lists all of the team's players and beside them those who are not hurt, the best first, with
// their position, name and rating.
void cFEFFarmTeam::UpdateLists() {
    char number[500];
    unsigned short name[400];
    cDatabaseTableManager* tables = gDatabase;
    ListTeamPlayers(&mActivePlayers, mTeam);
    ListHealthyPlayers(&mInactivePlayers, mTeam);
    SortByOverall(&mActivePlayers, 1);
    SortByOverall(&mInactivePlayers, 1);
    mActiveGrid->SetHighlighted(false);
    mInactiveGrid->SetHighlighted(false);
    for (int i = 0; i < 2; ++i) {
        cFEGridGroup* grid;
        if (i == 0) {
            mActiveGrid->SetRowCount(mActivePlayers.GetCount(), false);
            grid = mActiveGrid;
        } else {
            mInactiveGrid->SetRowCount(mInactivePlayers.GetCount(), false);
            grid = mInactiveGrid;
        }
        grid->Init();
        for (int row = 0; row < grid->GetRowCount(); ++row) {
            unsigned int player = i == 0 ? mActivePlayers[row] : mInactivePlayers[row];
            int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
            grid->SetCellText(row, 0, GetPositionName(position), FEELEMENT_TEXT_BUTTON);
            FormatPlayerName(name, player, FENAME_INITIAL);
            grid->SetCellText(row, 1, name, FEELEMENT_TEXT_BUTTON);
            float overall = GetOverallRating(GetPlayerOverall(player, 0));
            sprintf(number, "%f", overall);
            grid->SetCellText(row, 2, number, FEELEMENT_TEXT);
            grid->SetCellSelected(row, 1, false);
        }
        grid->SetHighlighted(true);
        if (mSelectedGrid != grid)
            grid->SetHighlighted(false);
    }
}

// The pointer selects a player, and picks the player unless one from the other list is picked.
bool cFEFFarmTeam::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mActiveGrid || element == mInactiveGrid) {
        cFEGridGroup* grid = (cFEGridGroup*)element;
        SetActiveGrid(grid);
        grid->SetSelection(row, 1);
        if (mPicked == PICKED_NONE || (mPicked == PICKED_ACTIVE && mSelectedGrid == mActiveGrid) ||
            (mPicked == PICKED_INACTIVE && mSelectedGrid == mInactiveGrid))
            MoveSelectedPlayer();
    }
    return false;
}

// The pointer selects a player and opens the player information bar.
bool cFEFFarmTeam::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mActiveGrid || element == mInactiveGrid) {
        cFEGridGroup* grid = (cFEGridGroup*)element;
        SetActiveGrid(grid);
        grid->SetSelection(row, 1);
        OnButton3(GetId());
    }
    return false;
}

// The message was closed: the selection is lit again.
void cFEFFarmTeam::OnMessageClosed(int choice, cFEMenuScreen* owner) {
    cFEFFarmTeam* screen = (cFEFFarmTeam*)owner;
    screen->mSelectedGrid->SetHighlighted(true);
}

// Whether the player information bar shows a player of the list in use.
bool cFEFFarmTeam::IsSelectedInfoShown() {
    if (mSelectedGrid == mInactiveGrid)
        return mPlayerInfoBar->GetPlayer1() != 0;
    if (mSelectedGrid == mActiveGrid)
        return mPlayerInfoBar->GetPlayer2() != 0;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFEFFarmTeam::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFEFFarmTeam::SetActiveGrid(cFEGridGroup* grid) {
    mSelectedGrid->SetHighlighted(false);
    if (grid == mInactiveGrid) {
        mSelectedGrid = grid;
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mActiveGrid) {
        mSelectedGrid = grid;
        mPlayerInfoBar->SelectSide(1, false);
    }
    mSelectedGrid->SetHighlighted(true);
    UpdateNavBar();
}

// The first button picks the selected player, drops the pick, or swaps the two players. The other
// one opens or closes the player information bar.
void cFEFFarmTeam::UpdateNavBar() {
    if (!mSelectedGrid->GetRowCount()) {
        mNavBar->Remove(3);
        mNavBar->Remove(0);
    } else {
        if (IsSelectedInfoShown())
            mNavBar->Add(3, 14242);
        else
            mNavBar->Add(3, 6703);
        if (IsPlayerInfoShown())
            mNavBar->Remove(0);
        else if ((mPicked == PICKED_ACTIVE && mSelectedGrid == mInactiveGrid) ||
                 (mPicked == PICKED_INACTIVE && mSelectedGrid == mActiveGrid))
            mNavBar->Add(0, 3602);
        else if ((mPicked == PICKED_ACTIVE && mSelectedGrid == mActiveGrid &&
                  mPickedRow == mSelectedGrid->GetRow()) ||
                 (mPicked == PICKED_INACTIVE && mSelectedGrid == mInactiveGrid &&
                  mPickedRow == mSelectedGrid->GetRow()))
            mNavBar->Add(0, 15255);
        else
            mNavBar->Add(0, 16);
    }
    mNavBar->AddBack();
}

// The selection in the list that is in use is lit only while the screen has the controller.
void cFEFFarmTeam::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mSelectedGrid->SetHighlighted(enabled);
}
