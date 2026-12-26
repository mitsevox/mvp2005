#include "common/frontend/screens/fecareerstats.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/playerlists.h"
#include "common/database/playerposition.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include <ctype.h>

// What was selected when the screen was left for the page of one player; -1 when it starts at the
// top.
int gCareerGrouping = -1;
int gCareerGroup = -1;
int gCareerPlayer = -1;
int gCareerLeague = -1;

// The names of the difficulties, which nothing reads.
static const char* sDifficultyNames[] = {"ROOKIE", "PRO", "ALLSTAR", "MVP"};

// Makes the lists, all of them empty.
cFECareerStats::cFECareerStats(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFECareerStats::Init() {
    cFEMenuScreen::Init();
}

// Shows the teams of the majors and their players. A franchise starts at the user's club, and
// coming back from the page of one player at that player.
void cFECareerStats::OnEnter() {
    cFEMenuScreen::OnEnter();
    mGroupGrid = Get("SORTGRP", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mPlayerGrid = Get("PLAYERGRP", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mGroupingSpin = Get("SORTSG", true)->AsSpinGroup();
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    mScrollSpin = Get("SCROLLSG", true)->AsSpinGroup();
    mGroupGrid->SetHighlightsRow(true);
    mGroupGrid->SetRowCount(MAX_TEAMS, false);
    mGroupGrid->Init();
    mPlayerGrid->SetHighlightsRow(true);
    mPlayerGrid->SetTextCapacity(30);
    mPlayerGrid->SetRowCount(MAX_ALL_PLAYERS, false);
    mPlayerGrid->Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, OnPlayerInfoClosed, 0, true, true,
                                true,
                                true);
    mPlayerInfoBar->ShowArrows(0, true);
    mPlayerInfoBar->ShowArrows(1, true);
    SetActiveList(ACTIVE_GROUPS);
    mLeagueList->Clear();
    mLeagueList->Add(16311, kTeamLevelMajor);
    mLeagueList->Add(16312, kTeamLevelAAA);
    mLeagueList->Add(16313, kTeamLevelAA);
    mLeagueList->Add(23066, kTeamLevelA);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    UpdateNavBar();
    ListTeams();
    Refresh(FILL_BOTH, -1, -1);
    if (cFESettings::Get()->IsFranchise()) {
        int team = GetAffiliate(lbl_8061930C->GetLabelRowWord(0), kTeamLevelMajor);
        mTeams[kTeamLevelMajor].First();
        for (int i = 0; i < mTeams[kTeamLevelMajor].GetCount(); i++) {
            if (team == mTeams[kTeamLevelMajor].Get()) {
                mGroupGrid->SetRow(i);
                break;
            }
            mTeams[kTeamLevelMajor].Step();
        }
        Refresh(FILL_PLAYERS, -1, -1);
    }
    if (gCareerGrouping != -1 && gCareerGroup != -1 && gCareerPlayer != -1) {
        mLeagueList->SetIndex(gCareerLeague);
        PrepareGroups(gCareerGrouping, GetLevel());
        mGroupingSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(gCareerGrouping);
        mGroupGrid->SetRow(gCareerGroup);
        mGroupGrid->Update();
        Refresh(FILL_BOTH, gCareerGroup, gCareerPlayer);
        mGroupGrid->Update();
        mPlayerGrid->SetRow(gCareerPlayer);
        mPlayerGrid->Update();
        mGroupGrid->SetHighlighted(false);
        mPlayerGrid->SetHighlighted(true);
        mActiveList = ACTIVE_PLAYERS;
        UpdateNavBar();
    }
}

// Has nothing of its own to do each frame.
void cFECareerStats::Update() {
    cFEMenuScreen::Update();
}

// Makes one of the two lists the one in use and lights it.
void cFECareerStats::SetActiveList(int list) {
    mActiveList = list;
    LightActiveList();
}

// Lights the list in use and darkens the other one.
void cFECareerStats::LightActiveList() {
    mGroupGrid->SetHighlighted(false);
    mPlayerGrid->SetHighlighted(false);
    mGroupGrid->SetHighlighted(mActiveList == ACTIVE_GROUPS);
    mPlayerGrid->SetHighlighted(mActiveList == ACTIVE_PLAYERS);
}

// Fills the lists that fill names and brings the arrows, the lights and the buttons up to date. The
// rows to select in the two lists are -1 to leave them.
void cFECareerStats::Refresh(int fill, int group, int player) {
    if (fill != FILL_NONE)
        FillLists(fill, group, player);
    if (mActiveList == ACTIVE_GROUPS)
        mGroupingSpin->SetArrowsVisible(true);
    else
        mGroupingSpin->SetArrowsVisible(false);
    LightActiveList();
    UpdateNavBar();
}

// Fills the list of the groups, the list of the players of the group that is selected, or both. The
// players always start at the top again, the row asked for or not.
void cFECareerStats::FillLists(int fill, int group, int player) {
    int grouping = mGroupingSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    PrepareGroups(grouping, GetLevel());
    if (fill == FILL_GROUPS || fill == FILL_BOTH) {
        switch (mGroupingSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex()) {
        case GROUP_BY_TEAM: {
            cTeamList<MAX_TEAMS>& teams = mTeams[GetLevel()];
            teams.First();
            mGroupGrid->SetRowCount(teams.GetCount() + 1, false);
            if (group != -1)
                mGroupGrid->SetRow(group);
            int i;
            for (i = 0; i < teams.GetCount(); i++) {
                mGroupGrid->SetCellValue(i, 0, GetTeamName0IdByKey(teams.Get()),
                                         FEELEMENT_TEXT_BUTTON);
                mTeamKeys[i] = teams.Get();
                teams.Step();
            }
            mGroupGrid->SetCellValue(i, 0, 6044, FEELEMENT_TEXT_BUTTON);
            mTeamKeys[i] = -1;
            mFreeAgentRow = i;
            break;
        }
        case GROUP_BY_POSITION:
            mGroupGrid->SetRowCount(NUM_POSITION_ROWS, false);
            if (group != -1)
                mGroupGrid->SetRow(group);
            mGroupGrid->SetCellValue(0, 0, 3712, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(1, 0, 3710, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(2, 0, 3702, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(3, 0, 3703, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(4, 0, 3704, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(5, 0, 3705, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(6, 0, 3701, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(7, 0, 3706, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(8, 0, 3707, FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellValue(9, 0, 3708, FEELEMENT_TEXT_BUTTON);
            break;
        case GROUP_BY_LETTER:
            mGroupGrid->SetRowCount(NUM_LETTERS, false);
            if (group != -1)
                mGroupGrid->SetRow(group);
            mGroupGrid->SetCellText(0, 0, "A", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(1, 0, "B", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(2, 0, "C", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(3, 0, "D", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(4, 0, "E", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(5, 0, "F", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(6, 0, "G", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(7, 0, "H", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(8, 0, "I", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(9, 0, "J", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(10, 0, "K", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(11, 0, "L", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(12, 0, "M", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(13, 0, "N", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(14, 0, "O", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(15, 0, "P", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(16, 0, "Q", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(17, 0, "R", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(18, 0, "S", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(19, 0, "T", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(20, 0, "U", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(21, 0, "V", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(22, 0, "W", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(23, 0, "X", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(24, 0, "Y", FEELEMENT_TEXT_BUTTON);
            mGroupGrid->SetCellText(25, 0, "Z", FEELEMENT_TEXT_BUTTON);
            break;
        }
        mGroupGrid->SetHighlighted(true);
    }
    if (fill == FILL_PLAYERS || fill == FILL_BOTH) {
        cPickList<int>* players = 0;
        int level = GetLevel();
        int row = mGroupGrid->GetRow();
        switch (mGroupingSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex()) {
        case GROUP_BY_TEAM:
            if (row == mFreeAgentRow)
                players = &mFreeAgents;
            else
                players = &mTeamPlayers[level][row];
            break;
        case GROUP_BY_POSITION:
            players = &mPositionPlayers[level][row];
            break;
        case GROUP_BY_LETTER:
            players = &mLetterPlayers[level][row];
            break;
        }
        players->First();
        mPlayerGrid->SetRowCount(players->GetCount(), false);
        if (player != -1)
            mPlayerGrid->SetRow(player);
        for (int i = 0; i < players->GetCount(); i++) {
            unsigned short text[100];
            FormatPlayerName(text, players->Get(), FENAME_POSITION);
            mPlayerGrid->SetCellText(i, 0, text, FEELEMENT_TEXT_BUTTON);
            mPlayers[i] = players->Get();
            players->Step();
        }
        mPlayerGrid->SetRow(0);
        mPlayerGrid->SetHighlighted(true);
    }
}

// Nothing to do when a choice is turned.
void cFECareerStats::OnSpin(cFESpinGroup* spin, bool next) {}

// Forgets what was selected, so that the screen starts at the top the next time.
bool cFECareerStats::OnBack(int pad) {
    gCareerGrouping = -1;
    gCareerGroup = -1;
    gCareerPlayer = -1;
    return true;
}

// Remembers what is selected, so that the screen comes back to it from the page of one player.
bool cFECareerStats::OnAccept(int pad) {
    gCareerGrouping = mGroupingSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    gCareerGroup = mGroupGrid->GetRow();
    gCareerPlayer = mPlayerGrid->GetRow();
    gCareerLeague = mLeagueSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    return true;
}

// A pick with the pointer goes over to the list it is in.
bool cFECareerStats::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mGroupGrid) {
        mActiveList = ACTIVE_GROUPS;
        HidePlayerInfo();
        Refresh(1, -1, -1);
    } else if (element == mPlayerGrid) {
        mActiveList = ACTIVE_PLAYERS;
        Refresh(-1, -1, -1);
    }
    return false;
}

// The pointer picks a player and opens the player's card.
bool cFECareerStats::Unk258(cFEElement* element, int cell, int row, int column) {
    if (element == mPlayerGrid) {
        mActiveList = ACTIVE_PLAYERS;
        mPlayerGrid->SetRow(row);
        Refresh(-1, -1, -1);
        OnButton3(GetId());
    }
    return false;
}

// The player information bar was closed: nothing to do.
void cFECareerStats::OnPlayerInfoClosed() {}

// Opens the player information bar with the selected player, or closes it.
bool cFECareerStats::OnButton3(int pad) {
    if (mPlayerGrid->GetRowCount() > 0) {
        if (mActiveList == ACTIVE_PLAYERS && mPlayerInfoBar->GetPlayer2() == 0) {
            mPlayerInfoBar->SetPlayer2(mPlayers[mPlayerGrid->GetRow()]);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        } else {
            mPlayerInfoBar->SetPlayer2(0);
        }
        UpdateNavBar();
        FrontendAudio::Get()->Play(163);
    }
    return true;
}

// Goes over to the other list.
bool cFECareerStats::OnLeft(int pad) {
    FrontendAudio::Get()->Play(155);
    mActiveList = GetOtherList(mActiveList);
    HidePlayerInfo();
    Refresh(-1, -1, -1);
    return true;
}

// Takes the button and does nothing with it.
bool cFECareerStats::OnLeftReleased(int pad) {
    return true;
}

// Goes over to the other list.
bool cFECareerStats::OnRight(int pad) {
    FrontendAudio::Get()->Play(156);
    mActiveList = GetOtherList(mActiveList);
    HidePlayerInfo();
    Refresh(-1, -1, -1);
    return true;
}

// Takes the button and does nothing with it.
bool cFECareerStats::OnRightReleased(int pad) {
    return true;
}

// Moves up in the list in use. In the list of what to show the players change at once.
bool cFECareerStats::OnUp(int pad) {
    GetActiveGrid()->OnUp();
    if (mActiveList == ACTIVE_GROUPS) {
        HidePlayerInfo();
        Refresh(1, -1, -1);
    }
    UpdatePlayerInfo();
    UpdateNavBar();
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFECareerStats::OnUpReleased(int pad) {
    GetActiveGrid()->OnUpReleased();
    UpdatePlayerInfo();
    UpdateNavBar();
    return true;
}

// Moves down in the list in use. In the list of what to show the players change at once.
bool cFECareerStats::OnDown(int pad) {
    GetActiveGrid()->OnDown();
    if (mActiveList == ACTIVE_GROUPS) {
        HidePlayerInfo();
        Refresh(1, -1, -1);
    }
    UpdatePlayerInfo();
    UpdateNavBar();
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFECareerStats::OnDownReleased(int pad) {
    GetActiveGrid()->OnDownReleased();
    UpdatePlayerInfo();
    UpdateNavBar();
    return true;
}

// Turns the sorting back, or goes up a page of ten players.
bool cFECareerStats::OnPrevious(int pad) {
    if (mActiveList == ACTIVE_GROUPS) {
        mGroupingSpin->OnPrevious(true);
        HidePlayerInfo();
        Refresh(2, -1, -1);
    } else if (!HasPlayer2() && mPlayerGrid->GetRowCount() > 0) {
        if (mPlayerGrid->GetRow() - 10 >= 0)
            mPlayerGrid->SetRow(mPlayerGrid->GetRow() - 10);
        else
            mPlayerGrid->SetRow(0);
        Get("SCROLLSG", true)->AsSpinGroup()->OnPrevious(true);
        UpdatePlayerInfo();
        Refresh(-1, -1, -1);
    }
    return false;
}

// Stops turning back the order of the list and the columns in view.
bool cFECareerStats::OnPreviousReleased(int pad) {
    mGroupingSpin->OnPreviousReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Turns the sorting on, or goes down a page of ten players.
bool cFECareerStats::OnNext(int pad) {
    if (mActiveList == ACTIVE_GROUPS) {
        mGroupingSpin->OnNext(true);
        HidePlayerInfo();
        Refresh(2, -1, -1);
    } else if (!HasPlayer2() && mPlayerGrid->GetRowCount() > 0) {
        if (mPlayerGrid->GetRow() + 10 < mPlayerGrid->GetRowCount())
            mPlayerGrid->SetRow(mPlayerGrid->GetRow() + 10);
        else
            mPlayerGrid->SetRow(mPlayerGrid->GetRowCount() - 1);
        Get("SCROLLSG", true)->AsSpinGroup()->OnNext(true);
        UpdatePlayerInfo();
        Refresh(-1, -1, -1);
    }
    return false;
}

// Stops turning on the order of the list and the columns in view.
bool cFECareerStats::OnNextReleased(int pad) {
    mGroupingSpin->OnNextReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Turns the league back. The selected group stays the one at the same place, or the last if
// there are fewer.
bool cFECareerStats::OnPrevious2(int pad) {
    int row = mGroupGrid->GetRow();
    int firstRow = mGroupGrid->GetFirstVisibleRow();
    mLeagueSpin->OnPrevious(true);
    HidePlayerInfo();
    Refresh(FILL_GROUPS, -1, -1);
    if (row < mGroupGrid->GetRowCount()) {
        mGroupGrid->SetFirstVisibleRow(firstRow);
        mGroupGrid->SetRow(row);
        mGroupGrid->SetHighlighted(true);
        LightActiveList();
    } else {
        mGroupGrid->SetRow(MAX(mGroupGrid->GetRowCount() - 1, 0));
    }
    Refresh(FILL_PLAYERS, -1, -1);
    return false;
}

// Stops turning the league back.
bool cFECareerStats::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return false;
}

// Turns the league on. The selected group stays the one at the same place, or the last if
// there are fewer.
bool cFECareerStats::OnNext2(int pad) {
    int row = mGroupGrid->GetRow();
    int firstRow = mGroupGrid->GetFirstVisibleRow();
    mLeagueSpin->OnNext(true);
    HidePlayerInfo();
    Refresh(FILL_GROUPS, -1, -1);
    if (row < mGroupGrid->GetRowCount()) {
        mGroupGrid->SetFirstVisibleRow(firstRow);
        mGroupGrid->SetRow(row);
        mGroupGrid->SetHighlighted(true);
        LightActiveList();
    } else {
        mGroupGrid->SetRow(MAX(mGroupGrid->GetRowCount() - 1, 0));
    }
    Refresh(FILL_PLAYERS, -1, -1);
    return false;
}

// Stops turning the league on.
bool cFECareerStats::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    return false;
}

// Goes on to the career of the selected player, or leaves the screen.
void cFECareerStats::OnNavBar(int command, int pad) {
    cFEScreenData* data = &cFESettings::Get()->mData;
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        OnBack(pad);
        break;
    case COMMAND_SHOW_CAREER:
        data->mEditedPlayer = mPlayers[mPlayerGrid->GetRow()];
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        OnAccept(pad);
        SetVisible(false);
        SetEnabled(false);
        break;
    }
}

// Whether the bar shows a player on its left side.
bool cFECareerStats::HasPlayer1() {
    return mPlayerInfoBar->GetPlayer1() != 0;
}

// Whether the bar shows a player on its right side.
bool cFECareerStats::HasPlayer2() {
    return mPlayerInfoBar->GetPlayer2() != 0;
}

// Whether the bar shows a player on the side of the list that is in use: the left one for the
// groups, the right one for the players.
bool cFECareerStats::IsPlayerInfoShown() {
    if (mActiveList == ACTIVE_GROUPS)
        return HasPlayer1();
    if (mActiveList == ACTIVE_PLAYERS)
        return HasPlayer2();
    return false;
}

// Offers what can be done with a player, while the players are in use and there are any.
void cFECareerStats::UpdateNavBar() {
    mNavBar->AddBack(1);
    if (mActiveList == ACTIVE_PLAYERS && mPlayerGrid->GetRowCount() > 0) {
        mNavBar->AddAccept(0);
        mNavBar->Add(3, IsPlayerInfoShown() ? 14242 : 6703);
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
}

// Another player was selected while the player information bar is up: the bar goes on to that one.
void cFECareerStats::UpdatePlayerInfo() {
    if (mActiveList == ACTIVE_PLAYERS && mPlayerInfoBar->GetPlayer2() != 0)
        mPlayerInfoBar->SetPlayer2(mPlayers[mPlayerGrid->GetRow()]);
}

// The number of the other one of the two lists.
int cFECareerStats::GetOtherList(int list) {
    return list == 0;
}

// The scroll buttons are only there while the second list is used. No player is picked.
void cFECareerStats::HidePlayerInfo() {
    if (mActiveList == ACTIVE_PLAYERS)
        mScrollSpin->SetVisible(true);
    else
        mScrollSpin->SetVisible(false);
    mPlayerInfoBar->SetPlayer1(0);
    mPlayerInfoBar->SetPlayer2(0);
    LightActiveList();
}

// The list in use, or 0.
cFEGridGroup* cFECareerStats::GetActiveGrid() {
    if (mActiveList == ACTIVE_PLAYERS)
        return mPlayerGrid;
    if (mActiveList == ACTIVE_GROUPS)
        return mGroupGrid;
    return 0;
}

// The level whose teams are listed.
int cFECareerStats::GetLevel() {
    return mLeagueList->GetValue();
}

// The row of a position in the list of positions.
int cFECareerStats::GetRowOfPosition(int position) {
    switch (position) {
    case POSITION_PITCHER:
        return 0;
    case POSITION_RELIEVER:
        return 1;
    case POSITION_FIRST_BASE:
        return 2;
    case POSITION_SECOND_BASE:
        return 3;
    case POSITION_THIRD_BASE:
        return 4;
    case POSITION_SHORTSTOP:
        return 5;
    case POSITION_CATCHER:
        return 6;
    case POSITION_LEFT_FIELD:
        return 7;
    case POSITION_CENTER_FIELD:
        return 8;
    case POSITION_RIGHT_FIELD:
        return 9;
    default:
        return 0;
    }
}

// Lists the teams of the majors by city, and under each level the affiliates in the same order.
void cFECareerStats::ListTeams() {
    ::ListTeams(&mTeams[kTeamLevelMajor], TEAMS_WITHOUT_ALL_STARS | TEAMS_MAJORS);
    SortTeamsByCity(&mTeams[kTeamLevelMajor], false);
    mTeams[kTeamLevelAAA].Clear();
    mTeams[kTeamLevelAAA].AppendList(mTeams[kTeamLevelMajor]);
    ReplaceByAffiliates(&mTeams[kTeamLevelAAA], kTeamLevelAAA);
    mTeams[kTeamLevelAA].Clear();
    mTeams[kTeamLevelAA].AppendList(mTeams[kTeamLevelMajor]);
    ReplaceByAffiliates(&mTeams[kTeamLevelAA], kTeamLevelAA);
    mTeams[kTeamLevelA].Clear();
    mTeams[kTeamLevelA].AppendList(mTeams[kTeamLevelMajor]);
    ReplaceByAffiliates(&mTeams[kTeamLevelA], kTeamLevelA);
}

// The place of a capital letter in the alphabet, or -1 for anything else.
static int GetLetterRow(char letter) {
    if (letter >= 'A' && letter <= 'Z')
        return letter - 'A';
    return -1;
}

// Sorts the players of a level into the groups, each by name. The free agents belong to the majors.
// In the other two groupings an empty list is added to every group, which only marks it as filled.
void cFECareerStats::GroupPlayers(int grouping, int level) {
    unsigned int i;
    unsigned int j;
    if (grouping == GROUP_BY_TEAM) {
        mTeams[level].First();
        for (i = 0; i < mTeams[level].GetCount(); i++) {
            ListTeamPlayers(&mTeamPlayers[level][i], mTeams[level].Get());
            SortByName(&mTeamPlayers[level][i], false);
            mTeamPlayers[level][i].First();
            mTeams[level].Step();
        }
        if (mFreeAgents.IsFilled() != 1) {
            ListFreeAgents(&mFreeAgents, 0);
            SortByName(&mFreeAgents, false);
            mFreeAgents.Rewind();
        }
    }
    if (grouping == GROUP_BY_POSITION) {
        for (i = 0; i < NUM_POSITION_ROWS; i++)
            mPositionPlayers[level][i].Clear();
        mTeams[level].First();
        PrepareGroups(GROUP_BY_TEAM, level);
        for (i = 0; i < mTeams[level].GetCount(); i++) {
            mTeamPlayers[level][i].First();
            for (j = 0; j < mTeamPlayers[level][i].GetCount(); j++) {
                int player = mTeamPlayers[level][i].Get();
                int position =
                    lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
                mPositionPlayers[level][GetRowOfPosition(position)].Append(player);
                mTeamPlayers[level][i].Step();
            }
            mTeams[level].Step();
        }
        if (level == kTeamLevelMajor) {
            unsigned int count = mFreeAgents.GetCount();
            for (i = 0; i < count; i++) {
                int player = mFreeAgents[i];
                int position =
                    lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
                int row = GetRowOfPosition(position);
                mPositionPlayers[level][row].Append(player);
            }
        }
        cPlayerList<40> none;
        none.Clear();
        for (i = 0; i < NUM_POSITION_ROWS; i++) {
            mPositionPlayers[level][i].AppendList(none);
            SortByName(&mPositionPlayers[level][i], false);
            mPositionPlayers[level][i].First();
        }
    }
    if (grouping == GROUP_BY_LETTER) {
        char name[64];
        mTeams[level].First();
        PrepareGroups(GROUP_BY_TEAM, level);
        for (i = 0; i < mTeams[level].GetCount(); i++) {
            mTeamPlayers[level][i].First();
            unsigned int count = mTeamPlayers[level][i].GetCount();
            for (j = 0; j < count; j++) {
                int player = mTeamPlayers[level][i][j];
                lbl_8061930C->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, name);
                name[0] = toupper(name[0]);
                int row = GetLetterRow(name[0]);
                if (row != -1)
                    mLetterPlayers[level][row].Append(player);
            }
            mTeams[level].Step();
        }
        if (level == kTeamLevelMajor) {
            unsigned int count = mFreeAgents.GetCount();
            for (i = 0; i < count; i++) {
                int player = mFreeAgents[i];
                lbl_8061930C->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, name);
                name[0] = toupper(name[0]);
                int row = GetLetterRow(name[0]);
                if (row != -1)
                    mLetterPlayers[level][row].Append(player);
            }
        }
        for (i = 0; i < NUM_LETTERS; i++) {
            cPlayerList<40> none;
            none.Clear();
            mLetterPlayers[level][i].AppendList(none);
            SortByName(&mLetterPlayers[level][i], false);
            mLetterPlayers[level][i].First();
        }
    }
}

// Sorts the players of a level into the groups the first time that they are asked for.
bool cFECareerStats::PrepareGroups(int grouping, int level) {
    switch (grouping) {
    case GROUP_BY_TEAM:
        if (mTeamPlayers[level][0].IsFilled() == 1)
            return true;
        break;
    case GROUP_BY_POSITION:
        if (mPositionPlayers[level][0].IsFilled() == 1)
            return true;
        break;
    case GROUP_BY_LETTER:
        if (mLetterPlayers[level][0].IsFilled() == 1)
            return true;
        break;
    }
    GroupPlayers(grouping, level);
    return false;
}
