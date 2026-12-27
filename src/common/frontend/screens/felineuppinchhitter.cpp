#include "common/frontend/screens/felineuppinchhitter.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/febatpitchinfo.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/audio/audio.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFELineupPinchHitter::cFELineupPinchHitter(const char* name, bool visible, bool enabled, int x,
                                           int y, int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
    mCell1 = 0;
    mCell2 = 0;
    mNavBar = 0;
    mPlayerInfoBar = 0;
    mBatPitchInfo = 0;
    mActiveGrid = 0;
    mPick1 = -1;
    mPick2 = -1;
    mIsBenchEmpty = false;
    mPlayerToReplace = 0;
    mIsDefensiveSub = false;
    mMustReplace = false;
}

// Finds the parts of the screen and shows the user's team in the game that is being played: the
// first of the two teams that has a controller.
void cFELineupPinchHitter::OnEnter() {
    cFEMenuScreen::OnEnter();
    mCell1 = Get("CELL1", true)->AsGridGroup();
    mCell2 = Get("CELL2", true)->AsGridGroup();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mBatPitchInfo = (cFEBatPitchInfo*)cFEManager::Get()->GetScreen("BATPITCHINFO");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, true, false);
    // The bar has no page with this title, so it stays where it is.
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_LEFT, 9281);
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9281);
    mPlayerToReplace = cFESettings::Get()->mData.mPlayerToReplace;
    mMustReplace = mPlayerToReplace != 0;
    mIsDefensiveSub = mPlayerToReplace != 0;
    mIsDefensiveSub |= cFESettings::Get()->mStamp == FE_STAMP_DEFENSIVE_SUB;
    Get("DEFENSETITLE", true)->SetVisible(false);
    Get("DEFENSESUB", true)->SetVisible(mIsDefensiveSub);
    Get("BATTINGORDERTIT", true)->SetVisible(false);
    Get("PITCHINGROTTITL", true)->SetVisible(false);
    Get("PINCHHITTITLE", true)->SetVisible(!mIsDefensiveSub);
    Get("PINCHRUNTITLE", true)->SetVisible(false);
    if (mIsDefensiveSub == true)
        PlaceTitle(Get("DEFENSESUB", true)->AsText(), Get("UNDERSCORE", true)->AsShape());
    else
        PlaceTitle(Get("PINCHHITTITLE", true)->AsText(), Get("UNDERSCORE", true)->AsShape());
    Get("SPINLIST", true)->SetVisible(false);
    ((cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR"))->HideTeam();
    mPick1 = -1;
    mPick2 = -1;
    mActiveGrid = mCell1;
    cBackend* game = gGameStore->mGames[0];
    if (game->mSettings->mControllerSlots[TEAM_HOME] != -1)
        ShowTeam(game->mGame.mState->mTeams[TEAM_HOME].mRecord.mKey);
    else
        ShowTeam(game->mGame.mState->mTeams[TEAM_AWAY].mRecord.mKey);
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
    mNavBar->Attach(this);
    UpdateNavBar();
    ShowSelectedPlayer();
}

// Keeps both lists on the column of the names and the player information bar on the selected
// player.
void cFELineupPinchHitter::Update() {
    cFEMenuScreen::Update();
    if (mCell1->GetColumn() != 1) {
        mCell1->SetColumn(1);
        if (mActiveGrid != mCell1)
            mCell1->SetHighlighted(false);
    }
    if (mCell2->GetColumn() != 1) {
        mCell2->SetColumn(1);
        if (mActiveGrid != mCell2)
            mCell2->SetHighlighted(false);
    }
    if (IsActivePlayerShown()) {
        if (mActiveGrid == mCell1) {
            if (mPlayerInfoBar->GetPlayer1() != mPlayers1[mActiveGrid->GetRow()])
                mPlayerInfoBar->SetPlayer1(mPlayers1[mActiveGrid->GetRow()]);
        } else if (mActiveGrid == mCell2 &&
                   mPlayerInfoBar->GetPlayer2() != mPlayers2[mActiveGrid->GetRow()]) {
            mPlayerInfoBar->SetPlayer2(mPlayers2[mActiveGrid->GetRow()]);
        }
    }
    UpdateNavBar();
}

// Picks the selected player from the list in use.
bool cFELineupPinchHitter::OnAccept(int pad) {
    if (IsPlayerInfoShown() || mIsBenchEmpty)
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mCell1) {
        PickFromList1(row);
    } else if (mActiveGrid == mCell2) {
        PickFromList2(row);
    }
    return true;
}

// Leaves the screen, unless both flags that hold it back are set.
bool cFELineupPinchHitter::OnBack(int pad) {
    if (!mIsDefensiveSub || !mMustReplace)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Opens or closes the player information bar for the selected player.
bool cFELineupPinchHitter::OnButton3(int pad) {
    if (IsActivePlayerShown()) {
        FrontendAudio::Get()->Play(163);
        if (mActiveGrid == mCell1)
            mPlayerInfoBar->SetPlayer1(0);
        else if (mActiveGrid == mCell2)
            mPlayerInfoBar->SetPlayer2(0);
    } else {
        int row = mActiveGrid->GetRow();
        unsigned int player;
        if (mActiveGrid == mCell1) {
            player = mPlayers1[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer1(player);
                mPlayerInfoBar->ShowArrows(0, mActiveGrid->GetRowCount() > 1);
            }
        } else if (mActiveGrid == mCell2) {
            player = mPlayers2[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer2(mPlayers2[row]);
                mPlayerInfoBar->ShowArrows(1, mActiveGrid->GetRowCount() > 1);
            }
        }
    }
    UpdateNavBar();
    mPlayerInfoBar->SelectSide(mActiveGrid == mCell1 ? 0 : 1, false);
    ShowSelectedPlayer();
    return true;
}

// Moves up in the list that is in use and shows the player there.
bool cFELineupPinchHitter::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFELineupPinchHitter::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFELineupPinchHitter::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFELineupPinchHitter::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the first list.
bool cFELineupPinchHitter::OnLeft(int pad) {
    if (mActiveGrid != mCell1)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mCell1);
    ShowSelectedPlayer();
    return false;
}

// Goes over to the second list, unless the screen keeps to the first.
bool cFELineupPinchHitter::OnRight(int pad) {
    if (!mIsBenchEmpty) {
        if (mActiveGrid != mCell2)
            FrontendAudio::Get()->Play(156);
        SetActiveGrid(mCell2);
        ShowSelectedPlayer();
    }
    return false;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPrevious(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPreviousReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNext(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNextReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPrevious2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPrevious2Released(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNext2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNext2Released(int pad) {
    return true;
}

// Offers the buttons that fit the selected row and what is picked already.
void cFELineupPinchHitter::UpdateNavBar() {
    if (!mIsDefensiveSub || !mMustReplace)
        mNavBar->AddBack();
    if (IsPlayerInfoShown()) {
        mNavBar->Remove(0);
    } else {
        bool canSwap = false;
        if (mPick1 != -1)
            canSwap = mActiveGrid != mCell1;
        else if (mPick2 != -1)
            canSwap = mActiveGrid != mCell2;
        if (canSwap)
            mNavBar->Add(0, 3602);
        else
            mNavBar->Add(0, 16);
        bool isPicked = (mActiveGrid == mCell1 && mPick1 == mActiveGrid->GetRow()) ||
                        (mActiveGrid == mCell2 && mPick2 == mActiveGrid->GetRow());
        if (isPicked)
            mNavBar->Add(0, 15255);
    }
    mNavBar->Add(3, IsActivePlayerShown() ? 14242 : 6703);
    if (mIsBenchEmpty)
        mNavBar->Remove(0);
    if ((mActiveGrid == mCell2 && !mPlayers2[mActiveGrid->GetRow()]) ||
        (mActiveGrid == mCell1 && !mPlayers1[mActiveGrid->GetRow()])) {
        mNavBar->Remove(3);
        if (mActiveGrid != mCell1 || mPick1 == -1)
            mNavBar->Remove(0);
    }
}

// Shows how the selected player bats and pitches, with the logo of the team.
void cFELineupPinchHitter::ShowSelectedPlayer() {
    int player = 0;
    if (mActiveGrid == mCell1) {
        player = mPlayers1[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, 0, 0);
    } else if (mActiveGrid == mCell2) {
        player = mPlayers2[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, 0, 0);
    }
    if (player)
        mBatPitchInfo->Get("TEAMLOGO", true)->AsShapeList()->SelectValue(mTeam);
}

// The pointer picks a player.
bool cFELineupPinchHitter::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell1) {
        if ((mPick1 == -1 && mPick2 == -1) || mPick1 == row || mPick1 != -1)
            PickFromList1(row);
        SetActiveGrid(mCell1);
    } else if (element == mCell2) {
        if (mPick1 == -1)
            PickFromList2(row);
        SetActiveGrid(mCell2);
    }
    ShowSelectedPlayer();
    return false;
}

// The player information button of the pointer: selects the row and opens or closes the bar for it.
bool cFELineupPinchHitter::OnRightClick(cFEElement* element, int cell, int row, int column) {
    cFEGridGroup* grid = (cFEGridGroup*)element;
    if (grid == mCell1) {
        SetActiveGrid(grid);
        grid->SetRow(row);
        OnButton3(GetId());
    } else if (grid == mCell2) {
        SetActiveGrid(grid);
        grid->SetRow(row);
        OnButton3(GetId());
    }
    ShowSelectedPlayer();
    return false;
}

// Shows a team from the top of its lists.
void cFELineupPinchHitter::ShowTeam(int team) {
    mTeam = team;
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFELineupPinchHitter::SetActiveGrid(cFEGridGroup* grid) {
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
    mActiveGrid = grid;
    grid->SetHighlighted(true);
    if (grid == mCell1) {
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mCell2) {
        mPlayerInfoBar->SelectSide(1, false);
    }
    UpdateNavBar();
}

// Drops the picks and fills both lists: the batting order, where only the player to replace can be
// selected, or everybody in a defensive substitution that does not have to replace anybody, and the
// bench without its pitchers. Somebody on the bench who cannot play any more is shown but cannot be
// selected.
void cFELineupPinchHitter::UpdateLists() {
    TeamSide side = GetSide();
    cBackend* game = gGameStore->mGames[0];
    cInGameState* state = game->mGame.mState;
    cInGameTeam* team = &state->mTeams[side];
    unsigned short name[40];
    unsigned short shortName[40];
    char string[100];
    if (mPick1 != -1) {
        mCell1->SetCellSelected(mPick1, 1, false);
        mPick1 = -1;
    }
    if (mPick2 != -1) {
        mCell2->SetCellSelected(mPick2, 1, false);
        mPick2 = -1;
    }
    int selected = mActiveGrid->GetRow();
    cFEGridGroup* grid = mCell1;
    grid->SetRowCount(team->mLineup.mOrder.GetCount(), false);
    grid->Init();
    int batter = team->GetPlayerID(team->mLineup.mOrder.GetPicked());
    for (unsigned char i = 0; i < team->mLineup.mOrder.GetCount(); ++i) {
        int player = team->GetBatter(i);
        unsigned char rosterIndex = team->FindRosterIndex(player, 1);
        mPlayers1[i] = player;
        PlayerPosition position = team->FindPositionByPlayer(player);
        sprintf(string, "%s", GetLineupPositionName(position));
        grid->SetCellText(i, 0, string, FEELEMENT_TEXT);
        if (!position) {
            FormatPlayerName(shortName, player, FENAME_INITIAL);
            USTR_sprintf(name, gLocale->GetText(14578), shortName);
        } else {
            FormatPlayerName(name, player, FENAME_INITIAL);
        }
        grid->SetCellText(i, 1, name, FEELEMENT_TEXT);
        int hand = team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_BATS, rosterIndex);
        grid->SetCellText(i, 2, gLocale->GetText(GetHandTextId(hand)), FEELEMENT_TEXT);
        sprintf(string, "%d%%",
                team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_ENERGYLEVEL, rosterIndex));
        grid->SetCellText(i, 3, string, FEELEMENT_TEXT);
        grid->SetRowEnabled(i, false);
        if ((!mIsDefensiveSub && player == batter) ||
            (mIsDefensiveSub == true && (player == mPlayerToReplace || !mMustReplace))) {
            bool isPitcher = false;
            if (rosterIndex == team->mLineup.mPositions[POSITION_PITCHER])
                isPitcher = team->IsPitcher(rosterIndex) == true;
            int canChange = game->CanChangePitcher(side);
            int hasReliever = team->HasReliever();
            if (!isPitcher || (canChange == true && hasReliever == true)) {
                grid->SetRowEnabled(i, true);
                if (!mIsDefensiveSub || (mPick1 == -1 && mMustReplace == true)) {
                    mPick1 = i;
                    grid->SetCellSelected(i, 1, true);
                }
            }
        }
    }
    grid->SetHighlighted(true);

    int hasDesignatedHitter = state->mTeams[TEAM_HOME].UsesDesignatedHitter();
    int designatedHitter =
        hasDesignatedHitter ? team->GetPlayerAtPosition(POSITION_DESIGNATED_HITTER) : 0;
    mIsBenchEmpty = true;
    int isInLineup[MAX_ROSTER_PLAYERS];
    for (int i = 0; i < MAX_ROSTER_PLAYERS; ++i)
        isInLineup[i] = 0;
    for (PlayerPosition position = POSITION_PITCHER; position < NUM_LINEUP_POSITIONS; ++position) {
        if (team->mLineup.mPositions[position] != NO_ROSTER_INDEX)
            isInLineup[team->mLineup.mPositions[position]] = 1;
    }
    int row = 0;
    grid = mCell2;
    grid->SetRowCount(team->mRosterCount, false);
    grid->Init();
    for (unsigned char i = 0; i < team->mRosterCount; ++i) {
        if (isInLineup[i] || team->IsPitcher(i))
            continue;
        int player = team->mPlayers.mEntries[i].mPlayerID;
        mPlayers2[row] = player;
        int position = team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, i);
        grid->SetCellText(row, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        grid->SetCellText(row, 1, name, FEELEMENT_TEXT);
        int hand = team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_BATS, i);
        grid->SetCellText(row, 2, gLocale->GetText(GetHandTextId(hand)), FEELEMENT_TEXT);
        sprintf(string, "%d%%", team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_ENERGYLEVEL, i));
        grid->SetCellText(row, 3, string, FEELEMENT_TEXT);
        if (!team->GetPlayerStatus(i)) {
            if (!hasDesignatedHitter || designatedHitter != player) {
                mIsBenchEmpty = false;
                ++row;
            }
        } else {
            if (!hasDesignatedHitter || designatedHitter != player) {
                grid->SetRowEnabled(row, false);
                ++row;
            }
        }
    }
    grid->SetRowCount(row, false);
    grid->SetHighlighted(true);
    if (mIsBenchEmpty == true) {
        mCell2->SetRow(0);
        mActiveGrid = mCell1;
    }
    SetActiveGrid(mActiveGrid);
    if (selected >= 0 && selected < mActiveGrid->GetRowCount())
        mActiveGrid->SetRow(selected);
}

// Picks a player of the first list to be swapped. With somebody of the second list picked already,
// the two change places. Picking the same player again puts the player back.
void cFELineupPinchHitter::PickFromList1(int row) {
    FrontendAudio::Get()->Play(163);
    if (mPick1 == -1) {
        if (mPick2 == -1) {
            mPick1 = row;
            mCell1->SetCellSelected(row, 1, true);
        } else {
            SwapPlayers(row, mPick2);
        }
    } else if (row == mPick1) {
        mCell1->SetCellSelected(row, 1, false);
        mPick1 = -1;
    } else {
        mCell1->SetCellSelected(mPick1, 1, false);
        mPick1 = row;
        mCell1->SetCellSelected(row, 1, true);
    }
}

// Picks a player of the second list to be swapped. With somebody of the first list picked already,
// the two change places. Picking the same player again puts the player back.
void cFELineupPinchHitter::PickFromList2(int row) {
    FrontendAudio::Get()->Play(163);
    if (mPick2 == -1) {
        if (mPick1 == -1) {
            mPick2 = row;
            mCell2->SetCellSelected(row, 1, true);
        } else {
            SwapPlayers(mPick1, row);
        }
    } else if (row == mPick2) {
        mCell2->SetCellSelected(row, 1, false);
        mPick2 = -1;
    } else {
        mCell2->SetCellSelected(mPick2, 1, false);
        mPick2 = row;
        mCell2->SetCellSelected(row, 1, true);
    }
}

// Puts a player of the bench into the game for a player of the batting order.
void cFELineupPinchHitter::SwapPlayers(int row1, int row2) {
    TeamSide side = GetSide();
    cInGameState* state = gGameStore->mGames[0]->mGame.mState;
    cInGameTeam* team = &state->mTeams[side];
    unsigned char rosterIndex = team->FindRosterIndex(mPlayers2[row2], 1);
    PlayerPosition position = team->FindPositionByPlayer(mPlayers1[row1]);
    state->Substitute(side, position, rosterIndex);
    if (mIsDefensiveSub == true && mMustReplace == true) {
        cFESettings::Get()->mData.mPlayerToReplace = 0;
        mNavBar->AddBack();
        mMustReplace = false;
    }
    UpdateLists();
    ShowSelectedPlayer();
}

// Whether the player information bar is open for the list that is used now.
bool cFELineupPinchHitter::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFELineupPinchHitter::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Which of the two teams in the game the screen shows. The away team counts only when somebody
// plays it.
TeamSide cFELineupPinchHitter::GetSide() {
    cBackend* game = gGameStore->mGames[0];
    cGameSettings* settings = game->mSettings;
    cInGameState* state = game->mGame.mState;
    if (mTeam == state->mTeams[TEAM_AWAY].mRecord.mKey &&
        settings->mControllerSlots[TEAM_AWAY] != -1)
        return TEAM_AWAY;
    return TEAM_HOME;
}
