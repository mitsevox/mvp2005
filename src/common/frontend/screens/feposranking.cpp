#include "common/frontend/screens/feposranking.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/playerposition.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// Starts on the right list with nobody held and the catchers shown.
cFEPosRanking::cFEPosRanking(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Fills the list of positions, from the catcher to the designated hitter.
void cFEPosRanking::Init() {
    cFEMenuScreen::Init();
    Get("POSITIONNAME", true)->AsTextList()->Clear();
    Get("POSITIONNAME", true)->AsTextList()->Add(3701, POSITION_CATCHER);
    Get("POSITIONNAME", true)->AsTextList()->Add(3702, POSITION_FIRST_BASE);
    Get("POSITIONNAME", true)->AsTextList()->Add(3703, POSITION_SECOND_BASE);
    Get("POSITIONNAME", true)->AsTextList()->Add(3704, POSITION_THIRD_BASE);
    Get("POSITIONNAME", true)->AsTextList()->Add(3705, POSITION_SHORTSTOP);
    Get("POSITIONNAME", true)->AsTextList()->Add(3706, POSITION_LEFT_FIELD);
    Get("POSITIONNAME", true)->AsTextList()->Add(3707, POSITION_CENTER_FIELD);
    Get("POSITIONNAME", true)->AsTextList()->Add(3708, POSITION_RIGHT_FIELD);
    Get("POSITIONNAME", true)->AsTextList()->Add(3709, POSITION_DESIGNATED_HITTER);
}

// Finds the parts of the screen, loads the rankings of the user's organization and numbers the ten
// places.
void cFEPosRanking::OnEnter() {
    unsigned short format[8];
    USTR_frombytes(format, (const unsigned char*)"%2d:");
    cFEMenuScreen::OnEnter();
    mGrids[LIST_RANKING] = Get("POSITIONGRP", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mSpins[LIST_RANKING] = Get("POSITIONSG", true)->AsSpinGroup();
    mGrids[LIST_ROSTER] = Get("ROSTERGRP", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mSpins[LIST_ROSTER] = Get("ROSTERSG", true)->AsSpinGroup();
    mGrids[LIST_RANKING]->SetHighlightsRow(true);
    mGrids[LIST_ROSTER]->SetHighlightsRow(true);
    mLists.mOrganization = gDatabase->GetLabelRowWord(0);
    LoadRankings();
    ListPlayers();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, OnInfoBarClosed, 0, true, true, true,
                                true);
    mPlayerInfoBar->ShowArrows(0, true);
    mPlayerInfoBar->ShowArrows(1, true);
    SetActiveList(LIST_ROSTER);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    UpdateNavBar();
    for (int i = 0; i < mGrids[LIST_RANKING]->GetRowCount(); i++) {
        unsigned short text[4];
        USTR_sprintf(text, format, i + 1);
        mGrids[LIST_RANKING]->SetCellText(i, 0, text, FEELEMENT_TEXT_BUTTON);
    }
    Refresh(LIST_BOTH);
}

// Has nothing of its own to do each frame.
void cFEPosRanking::Update() {
    cFEMenuScreen::Update();
}

// Lights the list in use and shows the arrows of its choice only.
void cFEPosRanking::LightActiveList() {
    mGrids[LIST_RANKING]->SetHighlighted(false);
    mGrids[LIST_ROSTER]->SetHighlighted(false);
    mGrids[mState.mActiveList]->SetHighlighted(true);
    mSpins[mState.mActiveList]->SetArrowsVisible(true);
    mSpins[GetOtherList(mState.mActiveList)]->SetArrowsVisible(false);
}

// Makes one of the two lists the one in use and lights it.
void cFEPosRanking::SetActiveList(int list) {
    mState.mActiveList = list;
    LightActiveList();
}

// Keeps the selection of the list in use on the column of the names.
void cFEPosRanking::OnEndFrame() {
    if (mGrids[mState.mActiveList]->GetColumn() != 1)
        mGrids[mState.mActiveList]->SetColumn(1);
    UpdateNavBar();
}

// Fills the given lists, if any, and brings the rest of the screen up to date.
void cFEPosRanking::Refresh(int lists) {
    if (lists != LIST_NONE)
        ShowLists(lists);
    ShowHeldPlayers();
    DisableRankedPlayers();
    LightActiveList();
}

// Fills the given lists with names, overall ratings and levels. The right one has the main position
// of each player too.
void cFEPosRanking::ShowLists(int lists) {
    cDatabaseTableManager* tables = gDatabase;
    unsigned short name[32];
    char text[500];

    if (lists == LIST_NONE)
        return;
    if (lists == LIST_RANKING || lists == LIST_BOTH) {
        for (int i = 0; i < mGrids[LIST_RANKING]->GetRowCount(); i++) {
            if (mLists.mRankings[GetPositionIndex()][i].IsEmpty()) {
                USTR_frombytes(name, (const unsigned char*)"<none>");
                mGrids[LIST_RANKING]->SetCellVisible(i, 2, false);
                mGrids[LIST_RANKING]->SetCellText(i, 3, "", FEELEMENT_TEXT_BUTTON);
            } else {
                FormatPlayerName(name, mLists.mRankings[GetPositionIndex()][i].mPlayer,
                                 FENAME_INITIAL);
                float overall = GetOverallRating(
                    GetPlayerOverall(mLists.mRankings[GetPositionIndex()][i].mPlayer, 0));
                sprintf(text, "%f", overall);
                mGrids[LIST_RANKING]->SetCellText(i, 2, text, FEELEMENT_TEXT);
                mGrids[LIST_RANKING]->SetCellVisible(i, 2, true);
                mGrids[LIST_RANKING]->SetCellValue(
                    i, 3, GetLevelText(mLists.mRankings[GetPositionIndex()][i].mLevel),
                    FEELEMENT_TEXT_BUTTON);
            }
            mGrids[LIST_RANKING]->SetCellText(i, 1, name, FEELEMENT_TEXT_BUTTON);
        }
        mGrids[LIST_RANKING]->SetHighlighted(true);
    }
    if (lists == LIST_ROSTER || lists == LIST_BOTH) {
        mGrids[LIST_ROSTER]->SetRowCount(mLists.mPlayerCount, false);
        mGrids[LIST_ROSTER]->Init();
        for (int i = 0; i < mLists.mPlayerCount; i++) {
            int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION,
                                                         mLists.mPlayers[i].mPlayer);
            mGrids[LIST_ROSTER]->SetCellText(i, 0, GetPositionName(position),
                                             FEELEMENT_TEXT_BUTTON);
            FormatPlayerName(name, mLists.mPlayers[i].mPlayer, FENAME_INITIAL);
            mGrids[LIST_ROSTER]->SetCellText(i, 1, name, FEELEMENT_TEXT_BUTTON);
            float overall = GetOverallRating(GetPlayerOverall(mLists.mPlayers[i].mPlayer, 0));
            sprintf(text, "%f", overall);
            mGrids[LIST_ROSTER]->SetCellText(i, 2, text, FEELEMENT_TEXT);
            mGrids[LIST_ROSTER]->SetCellValue(i, 3, GetLevelText(mLists.mPlayers[i].mLevel),
                                              FEELEMENT_TEXT_BUTTON);
        }
        mGrids[LIST_ROSTER]->SetRow(0);
        mGrids[LIST_ROSTER]->SetHighlighted(true);
    }
}

// Nothing to do when a choice is turned.
void cFEPosRanking::OnSpin(cFESpinGroup* spin, bool next) {}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnBack(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnAccept(int pad) {
    return true;
}

// A press on a player holds him, or lets him go when he is the one held.
bool cFEPosRanking::OnPointer(cFEElement* element, int cell, int row, int column) {
    ClearInfoBar(LIST_BOTH);
    if (element == mGrids[LIST_ROSTER]) {
        SetActiveList(LIST_ROSTER);
        if (mState.mHeldRank == -1 && mState.mHeldPlayer == -1)
            OnNavBar(COMMAND_HOLD, GetId());
        else if (mState.mHeldPlayer == row)
            OnNavBar(COMMAND_LET_GO, GetId());
    } else if (element == mGrids[LIST_RANKING]) {
        SetActiveList(LIST_RANKING);
        if (mState.mHeldRank == -1 && mState.mHeldPlayer == -1)
            OnNavBar(COMMAND_HOLD, GetId());
        else if (mState.mHeldRank == row)
            OnNavBar(COMMAND_LET_GO, GetId());
    }
    LightActiveList();
    return false;
}

// Shows a player on the bar, or takes him off, like the button for that.
bool cFEPosRanking::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mGrids[LIST_ROSTER]) {
        SetActiveList(LIST_ROSTER);
        ((cFEGridGroup*)element)->SetRow(row);
        OnButton3(GetId());
    } else if (element == mGrids[LIST_RANKING]) {
        SetActiveList(LIST_RANKING);
        ((cFEGridGroup*)element)->SetRow(row);
        OnButton3(GetId());
    }
    return false;
}

// Does nothing.
void cFEPosRanking::OnInfoBarClosed() {}

// Shows the selected player on his side of the bar, or takes the player there off.
bool cFEPosRanking::OnButton3(int pad) {
    if (GetSelected(mState.mActiveList).GetPlayer()) {
        if (mState.mActiveList == LIST_ROSTER) {
            if (!mPlayerInfoBar->GetPlayer2()) {
                mPlayerInfoBar->SetPlayer2(GetSelected(mState.mActiveList).GetPlayer());
                mPlayerInfoBar->SelectSide(1, false);
            } else {
                mPlayerInfoBar->SetPlayer2(0);
                mGrids[LIST_ROSTER]->SetHighlighted(true);
            }
        } else if (mState.mActiveList == LIST_RANKING) {
            if (!mPlayerInfoBar->GetPlayer1()) {
                mPlayerInfoBar->SetPlayer1(GetSelected(mState.mActiveList).GetPlayer());
                mPlayerInfoBar->SelectSide(0, false);
            } else {
                mPlayerInfoBar->SetPlayer1(0);
                mGrids[LIST_RANKING]->SetEnabled(true);
            }
        }
        UpdateNavBar();
        FrontendAudio::Get()->Play(163);
    }
    return true;
}

// Goes over to the other list.
bool cFEPosRanking::OnLeft(int pad) {
    FrontendAudio::Get()->Play(155);
    mState.mActiveList = GetOtherList(mState.mActiveList);
    Refresh(LIST_NONE);
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnLeftReleased(int pad) {
    return true;
}

// Goes over to the other list.
bool cFEPosRanking::OnRight(int pad) {
    FrontendAudio::Get()->Play(156);
    mState.mActiveList = GetOtherList(mState.mActiveList);
    Refresh(LIST_NONE);
    return true;
}

// Takes the button and does nothing with it.
bool cFEPosRanking::OnRightReleased(int pad) {
    return true;
}

// Moves up the list in use.
bool cFEPosRanking::OnUp(int pad) {
    mGrids[mState.mActiveList]->OnUp();
    UpdateInfoBar(mState.mActiveList);
    UpdateNavBar();
    return true;
}

// Stops moving up the list in use.
bool cFEPosRanking::OnUpReleased(int pad) {
    mGrids[mState.mActiveList]->OnUpReleased();
    UpdateInfoBar(mState.mActiveList);
    UpdateNavBar();
    return true;
}

// Moves down the list in use.
bool cFEPosRanking::OnDown(int pad) {
    mGrids[mState.mActiveList]->OnDown();
    UpdateInfoBar(mState.mActiveList);
    UpdateNavBar();
    return true;
}

// Stops moving down the list in use.
bool cFEPosRanking::OnDownReleased(int pad) {
    mGrids[mState.mActiveList]->OnDownReleased();
    UpdateInfoBar(mState.mActiveList);
    UpdateNavBar();
    return true;
}

// Turns the choice over the list in use back: another position on the left, the players of the
// position or all of them on the right. Nobody is held after that.
bool cFEPosRanking::OnPrevious(int pad) {
    mState.mHeldPlayer = -1;
    mState.mHeldRank = -1;
    mSpins[mState.mActiveList]->OnPrevious(true);
    if (mState.mActiveList == LIST_ROSTER) {
        mState.mRosterView =
            mSpins[mState.mActiveList]->Get("ROSTERVIEW", true)->AsTextList()->GetIndex();
        ListPlayers();
        Refresh(mState.mActiveList);
    } else if (mState.mActiveList == LIST_RANKING) {
        mState.mPosition = Get("POSITIONNAME", true)
                        ->AsTextList()
                        ->GetValueAt(Get("POSITIONNAME", true)->AsTextList()->GetIndex());
        ListPlayers();
        if (mState.mRosterView != ROSTER_VIEW_ALL)
            Refresh(LIST_BOTH);
        else
            Refresh(mState.mActiveList);
    }
    return false;
}

// Lets go of the arrow of the choice.
bool cFEPosRanking::OnPreviousReleased(int pad) {
    mSpins[mState.mActiveList]->OnPreviousReleased();
    return false;
}

// Turns the choice over the list in use on: another position on the left, the players of the
// position or all of them on the right. Nobody is held after that.
bool cFEPosRanking::OnNext(int pad) {
    mState.mHeldPlayer = -1;
    mState.mHeldRank = -1;
    mSpins[mState.mActiveList]->OnNext(true);
    if (mState.mActiveList == LIST_ROSTER) {
        mState.mRosterView =
            mSpins[mState.mActiveList]->Get("ROSTERVIEW", true)->AsTextList()->GetIndex();
        ListPlayers();
        Refresh(mState.mActiveList);
    } else if (mState.mActiveList == LIST_RANKING) {
        mState.mPosition = Get("POSITIONNAME", true)
                        ->AsTextList()
                        ->GetValueAt(Get("POSITIONNAME", true)->AsTextList()->GetIndex());
        ListPlayers();
        if (mState.mRosterView != ROSTER_VIEW_ALL)
            Refresh(LIST_BOTH);
        else
            Refresh(mState.mActiveList);
    }
    return false;
}

// Lets go of the arrow of the choice.
bool cFEPosRanking::OnNextReleased(int pad) {
    mSpins[mState.mActiveList]->OnNextReleased();
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnPrevious2(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnPrevious2Released(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnNext2(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEPosRanking::OnNext2Released(int pad) {
    return false;
}

// Does what the pressed button of the bar says.
void cFEPosRanking::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        SaveRankings();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_HOLD:
        FrontendAudio::Get()->Play(157);
        if (mState.mActiveList == LIST_ROSTER)
            mState.mHeldPlayer = mGrids[LIST_ROSTER]->GetRow();
        else
            mState.mHeldRank = mGrids[mState.mActiveList]->GetRow();
        Refresh(LIST_NONE);
        break;
    case COMMAND_LET_GO:
        FrontendAudio::Get()->Play(158);
        if (mState.mActiveList == LIST_ROSTER)
            mState.mHeldPlayer = -1;
        else
            mState.mHeldRank = -1;
        Refresh(LIST_NONE);
        break;
    case COMMAND_ASSIGN:
        FrontendAudio::Get()->Play(157);
        if (mState.mActiveList == LIST_RANKING) {
            mLists.mRankings[GetPositionIndex()][mGrids[LIST_RANKING]->GetRow()] =
                mLists.mPlayers[mState.mHeldPlayer];
            mState.mHeldPlayer = -1;
            mState.mHeldRank = -1;
            Refresh(LIST_RANKING);
        } else {
            mLists.mRankings[GetPositionIndex()][mState.mHeldRank] = GetSelected(LIST_ROSTER);
            mState.mHeldPlayer = -1;
            mState.mHeldRank = -1;
            Refresh(LIST_RANKING);
        }
        break;
    case COMMAND_REMOVE:
        FrontendAudio::Get()->Play(157);
        if (mState.mActiveList == LIST_RANKING) {
            mLists.mRankings[GetPositionIndex()][mGrids[LIST_RANKING]->GetRow()].Clear();
            mState.mHeldRank = -1;
            Refresh(LIST_RANKING);
            ClearInfoBar(mState.mActiveList);
        } else {
            for (int rank = 0; rank < NUM_RANKS; rank++) {
                for (int position = 0; position < NUM_POSITIONS; position++) {
                    if (mLists.mRankings[position][rank] == GetSelected(LIST_ROSTER))
                        mLists.mRankings[position][rank].Clear();
                }
            }
            mState.mHeldPlayer = -1;
            Refresh(LIST_RANKING);
        }
        break;
    case COMMAND_SWAP: {
        FrontendAudio::Get()->Play(157);
        cRankedPlayer selected = GetSelected(LIST_RANKING);
        mLists.mRankings[GetPositionIndex()][mGrids[LIST_RANKING]->GetRow()] =
            mLists.mRankings[GetPositionIndex()][mState.mHeldRank];
        mLists.mRankings[GetPositionIndex()][mState.mHeldRank] = selected;
        mState.mHeldRank = -1;
        ClearInfoBar(mState.mActiveList);
        Refresh(LIST_RANKING);
        break;
    }
    case COMMAND_CLOSE_GAP:
        FrontendAudio::Get()->Play(157);
        CloseGap(mState.mPosition);
        ClearInfoBar(mState.mActiveList);
        Refresh(LIST_RANKING);
        break;
    }
}

// Whether the bar shows a player on its left side.
bool cFEPosRanking::HasPlayer1() {
    return mPlayerInfoBar->GetPlayer1() != 0;
}

// Whether the bar shows a player on its right side.
bool cFEPosRanking::HasPlayer2() {
    return mPlayerInfoBar->GetPlayer2() != 0;
}

// Whether the bar shows a player on the side of the list in use.
bool cFEPosRanking::IsActivePlayerShown() {
    if (mState.mActiveList == LIST_RANKING)
        return HasPlayer1();
    if (mState.mActiveList == LIST_ROSTER)
        return HasPlayer2();
    return false;
}

// Puts the buttons on the bar that go with the selected and the held player.
void cFEPosRanking::UpdateNavBar() {
    mNavBar->AddBack(COMMAND_BACK);
    if (GetSelected(mState.mActiveList).GetPlayer())
        mNavBar->Add(3, IsActivePlayerShown() ? 14242 : 6703);
    else
        mNavBar->Remove(3);
    switch (mState.mActiveList) {
    case LIST_RANKING: {
        bool isRestEmpty = true;
        for (int i = mGrids[LIST_RANKING]->GetRow(); i < NUM_RANKS; i++) {
            if (mLists.mRankings[GetPositionIndex()][i].GetPlayer()) {
                isRestEmpty = false;
                break;
            }
        }
        if (isRestEmpty)
            mNavBar->Remove(2);
        else if (!GetSelected(mState.mActiveList).GetPlayer())
            mNavBar->Add(2, 6726, COMMAND_CLOSE_GAP);
        else
            mNavBar->Add(2, 6726, COMMAND_REMOVE);
        if (mState.mHeldPlayer == -1 && (mState.mHeldRank == -1 || AreBothEmpty()))
            mNavBar->Add(0, 16, COMMAND_HOLD);
        else if (mState.mHeldRank == mGrids[mState.mActiveList]->GetRow())
            mNavBar->Add(0, 15255, COMMAND_LET_GO);
        else if (CanFillSelected())
            mNavBar->Add(0, 6725, COMMAND_ASSIGN);
        else if (mState.mHeldRank != -1 && CanSwap())
            mNavBar->Add(0, 3602, COMMAND_SWAP);
        else if (CanReplaceSelected())
            mNavBar->Add(0, 22312, COMMAND_ASSIGN);
        break;
    }
    case LIST_ROSTER:
        if (IsSelectedPlayerFree() || mLists.mPlayerCount <= 0)
            mNavBar->Remove(2);
        else
            mNavBar->Add(2, 6726, COMMAND_REMOVE);
        if (mState.mHeldRank == -1 && mState.mHeldPlayer != mGrids[LIST_ROSTER]->GetRow()
            && IsSelectedPlayerFree())
            mNavBar->Add(0, 16, COMMAND_HOLD);
        else if (mState.mHeldPlayer == mGrids[mState.mActiveList]->GetRow())
            mNavBar->Add(0, 15255, COMMAND_LET_GO);
        else if (CanFillHeld())
            mNavBar->Add(0, 6725, COMMAND_ASSIGN);
        else if (CanReplaceHeld())
            mNavBar->Add(0, 22312, COMMAND_ASSIGN);
        else if (!IsSelectedPlayerFree())
            mNavBar->Remove(0);
        break;
    }
}

// Lists the organization's position players for the right list, best first: those of the position
// or all of them.
void cFEPosRanking::ListPlayers() {
    cPlayerList<120> players;
    cDatabaseTableManager* tables = gDatabase;

    ListOrganizationPlayers(&players, mLists.mOrganization);
    RemovePitchers(&players);
    SortByOverall(&players, true);
    mLists.mPlayerCount = players.GetCount();
    players.First();
    if (mState.mRosterView == ROSTER_VIEW_POSITION) {
        int count = 0;
        for (int i = 0; i < mLists.mPlayerCount; i++) {
            if (mState.mPosition
                == tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, players.Get())) {
                mLists.mPlayers[count].mLevel =
                    gDatabase->GetTeamLevel(tables->GetPlayerTeam(players.Get()));
                mLists.mPlayers[count].mPlayer = players.Get();
                count++;
            }
            players.Step();
        }
        mLists.mPlayerCount = count;
    } else {
        for (int i = 0; i < mLists.mPlayerCount; i++) {
            mLists.mPlayers[i].mLevel =
                gDatabase->GetTeamLevel(tables->GetPlayerTeam(players.Get()));
            mLists.mPlayers[i].mPlayer = players.Get();
            players.Step();
        }
    }
}

// Writes the rankings back into the database.
void cFEPosRanking::SaveRankings() {
    for (int position = 1; position <= NUM_POSITIONS; position++) {
        for (int rank = 0; rank < NUM_RANKS; rank++)
            gDatabase->WritePayloadRowWord(mLists.mOrganization, position, rank,
                                              mLists.mRankings[position - 1][rank].mPlayer);
    }
}

// Reads the rankings from the database, without the players that the organization has lost.
void cFEPosRanking::LoadRankings() {
    gDatabase->DropLostPlayers(mLists.mOrganization);
    for (int position = 1; position <= NUM_POSITIONS; position++) {
        for (int rank = 0; rank < NUM_RANKS; rank++) {
            int row = position - 1;
            unsigned int player =
                gDatabase->ReadPayloadRowWord(mLists.mOrganization, position, rank);
            mLists.mRankings[row][rank].mPlayer = player;
            if (mLists.mRankings[row][rank].IsEmpty()) {
                mLists.mRankings[row][rank].mLevel = kTeamLevelCount;
            } else {
                unsigned int team = gDatabase->GetPlayerTeam(player);
                mLists.mRankings[row][rank].mLevel = gDatabase->GetTeamLevel(team);
            }
        }
    }
}

// The other one of the two lists.
int cFEPosRanking::GetOtherList(int list) {
    return list != 1;
}

// The player selected in the given list, or nobody.
cRankedPlayer cFEPosRanking::GetSelected(int list) {
    cRankedPlayer player;

    switch (list) {
    case LIST_ROSTER:
        if (mGrids[LIST_ROSTER]->GetRow() < mLists.mPlayerCount)
            return mLists.mPlayers[mGrids[LIST_ROSTER]->GetRow()];
        break;
    case LIST_RANKING:
        return mLists.mRankings[GetPositionIndex()][mGrids[LIST_RANKING]->GetRow()];
    }
    return player;
}

// The player held in the given list, or nobody.
cRankedPlayer cFEPosRanking::GetHeld(int list) {
    cRankedPlayer player;

    switch (list) {
    case LIST_ROSTER:
        if (mState.mHeldPlayer > mLists.mPlayerCount)
            return player;
        if (mState.mHeldPlayer == -1)
            return player;
        return mLists.mPlayers[mState.mHeldPlayer];
    case LIST_RANKING:
        if (mState.mHeldRank != -1)
            return mLists.mRankings[GetPositionIndex()][mState.mHeldRank];
        break;
    default:
        return player;
    }
    return player;
}

// Marks the held player in each list, and nobody else.
void cFEPosRanking::ShowHeldPlayers() {
    for (int i = 0; i < NUM_RANKS; i++)
        mGrids[LIST_RANKING]->SetCellSelected(i, 1, i == mState.mHeldRank);
    for (int i = 0; i < mLists.mPlayerCount; i++)
        mGrids[LIST_ROSTER]->SetCellSelected(i, 1, i == mState.mHeldPlayer);
}

// Grays out the players of the right list that are ranked at any position.
void cFEPosRanking::DisableRankedPlayers() {
    mGrids[LIST_ROSTER]->SetSkipsDisabled(false);
    for (int i = 0; i < mLists.mPlayerCount; i++) {
        mGrids[LIST_ROSTER]->SetRowEnabled(i, true);
        for (int rank = 0; rank < NUM_RANKS; rank++) {
            for (int position = 0; position < NUM_POSITIONS; position++) {
                if (mLists.mRankings[position][rank].GetPlayer() == mLists.mPlayers[i].GetPlayer())
                    mGrids[LIST_ROSTER]->SetRowEnabled(i, false);
            }
        }
    }
}

// Moves everyone below the selected place of the position up by one, and keeps the held player
// held.
void cFEPosRanking::CloseGap(int position) {
    position--;
    cRankedPlayer held = GetHeld(LIST_RANKING);
    for (int i = mGrids[mState.mActiveList]->GetRow(); i < NUM_RANKS - 1; i++)
        mLists.mRankings[position][i] = mLists.mRankings[position][i + 1];
    mLists.mRankings[position][NUM_RANKS - 1].Clear();
    if (held.GetPlayer()) {
        for (int i = 1; i < NUM_RANKS; i++) {
            if (mLists.mRankings[position][i].GetPlayer() == held.GetPlayer()) {
                mState.mHeldRank = i;
                break;
            }
        }
    } else {
        mState.mHeldRank = -1;
    }
}

// Puts the selected player on his side of the bar, if the bar shows somebody there.
void cFEPosRanking::UpdateInfoBar(int list) {
    switch (list) {
    case LIST_ROSTER:
        if (mPlayerInfoBar->GetPlayer2())
            mPlayerInfoBar->SetPlayer2(GetSelected(mState.mActiveList).GetPlayer());
        break;
    case LIST_RANKING:
        if (mPlayerInfoBar->GetPlayer1())
            mPlayerInfoBar->SetPlayer1(GetSelected(mState.mActiveList).GetPlayer());
        break;
    }
}

// Takes the players of the given lists off the bar.
void cFEPosRanking::ClearInfoBar(int lists) {
    if (lists == LIST_RANKING || lists == LIST_BOTH) {
        mPlayerInfoBar->SetPlayer1(0);
        mGrids[LIST_RANKING]->SetHighlighted(true);
    }
    if (lists == LIST_ROSTER || lists == LIST_BOTH) {
        mPlayerInfoBar->SetPlayer2(0);
        mGrids[LIST_ROSTER]->SetHighlighted(true);
    }
    LightActiveList();
}
