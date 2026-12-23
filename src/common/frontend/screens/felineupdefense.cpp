#include "common/frontend/screens/felineupdefense.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/databasecolumns.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/picklist.h"
#include "common/database/playerlists.h"
#include "common/database/playerposition.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/febatpitchinfo.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/audio/audio.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Has the computer set the rosters of an organization.
extern "C" void fn_8055EAFC(unsigned int organization);

// Sets the roster of a team without an organization.
extern "C" void fn_8055F5A0(unsigned int team);

// The position in the field that each row of the list of fielders shows.
static int sPositions[] = {POSITION_FIRST_BASE,  POSITION_SECOND_BASE, POSITION_THIRD_BASE,
                           POSITION_SHORTSTOP,   POSITION_LEFT_FIELD,  POSITION_CENTER_FIELD,
                           POSITION_RIGHT_FIELD, POSITION_CATCHER,     POSITION_DESIGNATED_HITTER,
                           POSITION_PITCHER};

// Starts with nothing looked up or chosen.
cFELineupDefense::cFELineupDefense(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
    mLineup = 0;
    mCell1 = 0;
    mCell2 = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mLineupList = 0;
    mLeagueList = 0;
    mNavBar = 0;
    mPlayerInfoBar = 0;
    mBatPitchInfo = 0;
    mActiveGrid = 0;
    mPick1 = -1;
    mPick2 = -1;
    mCanChangeLineup = false;
    mIsFranchise = true;
}

// Finds the parts of the screen, shows the user's team, and picks the player it was opened for.
void cFELineupDefense::OnEnter() {
    cFEMenuScreen::OnEnter();
    mIsFranchise = cFESettings::Get()->IsFranchise();
    mCell1 = Get("CELL1", true)->AsGridGroup();
    mCell2 = Get("CELL2", true)->AsGridGroup();
    mTeamSpin = Get("TEAMSG", true)->AsSpinGroup();
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mTeamLogo = Get("TEAMLOGO", true)->AsShapeList();
    mTeamName = Get("TEAMNAME", true)->AsTextList();
    mTeamLogo->Clear();
    mTeamName->Clear();
    mTeamLogo->AddTeams(true);
    mTeamName->AddTeams(true);
    mTeamLogo->SetUnk20(1);
    mTeamName->SetUnk20(1);
    mLineupList = Get("LINEUPTL", true)->AsTextList();
    mLeagueList = Get("LEAGUE", true)->AsTextList();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mBatPitchInfo = (cFEBatPitchInfo*)cFEManager::Get()->GetScreen("BATPITCHINFO");
    bool isFixed = cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_DISALLOW_LINEUP_CHANGE;
    mCanChangeLineup = !isFixed;
    mPlayerInfoBar->ShowPlayers(0, 0, 0, 1, 0, 0, 1, 1, 1, !mIsFranchise);
    mPlayerInfoBar->SetPage(0, 14949);
    mPlayerInfoBar->SetPage(1, 14949);
    Get("LINEUPGROUP", true)->SetVisible(true);
    Get("DEFENSETITLE", true)->SetVisible(true);
    Get("DEFENSESUB", true)->SetVisible(false);
    Get("BATTINGORDERTIT", true)->SetVisible(false);
    Get("PITCHINGROTTITL", true)->SetVisible(false);
    Get("PINCHHITTITLE", true)->SetVisible(false);
    Get("PINCHRUNTITLE", true)->SetVisible(false);
    PlaceTitle(Get("DEFENSETITLE", true)->AsText(), Get("UNDERSCORE", true)->AsShape());
    bool isFranchise = cFESettings::Get()->IsFranchise();
    Get("SPINLIST", true)->SetVisible(!isFranchise);
    Get("SPINLIST", true)->SetEnabled(!isFranchise);
    mLineupList->SetVisible(true);
    unsigned int team;
    if (isFranchise)
        team = cFESettings::Get()->mData.GetUnk600Payload();
    else
        team = cFESettings::GetUserTeamKey();
    int lineup = cFESettings::Get()->mData.mUnk4C0;
    mPick1 = -1;
    mPick2 = -1;
    mActiveGrid = mCell1;
    ShowTeam(team);
    SetLineup(lineup);
    mLeagueList->SetIndex(lbl_8061930C->GetTeamLevel(team));
    mNavBar->Attach(this);
    UpdateNavBar();
    if (cFESettings::Get()->mData.mUnk590) {
        unsigned int player = cFESettings::Get()->mData.mUnk594;
        for (int i = 0; i < MAX_ROSTER_PLAYERS && player; ++i) {
            if (mFielders[i] == player) {
                mCell1->SetRow(i);
                mCell1->SetHighlighted(true);
                mCell2->SetHighlighted(false);
                PickFromList1(i);
                player = 0;
            }
        }
        for (int i = 0; i < MAX_ROSTER_PLAYERS && player; ++i) {
            if (mBenchPlayers[i] == player) {
                mCell2->SetRow(i);
                mCell2->SetHighlighted(true);
                mCell1->SetHighlighted(false);
                PickFromList2(i);
                player = 0;
            }
        }
    }
    ShowSelectedPlayer();
}

// Keeps both lists on the column with the names, and the player information bar on the selected
// player. The team cannot be changed while that bar is open.
void cFELineupDefense::Update() {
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
            if (mPlayerInfoBar->GetPlayer1() != mFielders[mActiveGrid->GetRow()])
                mPlayerInfoBar->SetPlayer1(mFielders[mActiveGrid->GetRow()]);
        } else if (mActiveGrid == mCell2) {
            if (mPlayerInfoBar->GetPlayer2() != mBenchPlayers[mActiveGrid->GetRow()])
                mPlayerInfoBar->SetPlayer2(mBenchPlayers[mActiveGrid->GetRow()]);
        }
    }
    UpdateNavBar();
    if (!cFESettings::Get()->IsFranchise() && mTeamSpin->mEnabled != !IsPlayerInfoShown())
        mTeamSpin->SetEnabled(!IsPlayerInfoShown());
}

// Picks the selected player of one of the two lists.
bool cFELineupDefense::OnAccept(int pad) {
    if (IsPlayerInfoShown())
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mCell1) {
        PickFromList1(row);
    } else if (mActiveGrid == mCell2) {
        PickFromList2(row);
    }
    return true;
}

// Leaves the screen, unless a lineup of the team or of one of its farm teams is incomplete and the
// user has to answer for it first.
bool cFELineupDefense::OnBack(int pad) {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (!cSeason::Get()->IsOffseason()) {
        if (!CheckLineups(mTeam))
            return true;
        unsigned int organization = tables->GetOrganization(mTeam);
        if (tables->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
            if (!CheckLineups(mTeam) ||
                !CheckLineups(tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization)) ||
                !CheckLineups(tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization)) ||
                !CheckLineups(tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization)) ||
                !CheckLineups(tables->ReadPayloadIntByKey(ORG_TEAM_A, organization)))
                return true;
        }
    }
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name, this);
    return true;
}

// Goes on to the next of the team's line-ups.
bool cFELineupDefense::OnButton2(int pad) {
    if (!mCanChangeLineup || IsPlayerInfoShown() == 1)
        return false;
    FrontendAudio::Get()->Play(163);
    mLineupList->Next();
    SetLineup(mLineupList->GetIndex());
    ShowSelectedPlayer();
    return true;
}

// Opens or closes the player information bar for the selected player.
bool cFELineupDefense::OnButton3(int pad) {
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
            player = mFielders[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer1(player);
                mPlayerInfoBar->ShowArrows(0, mActiveGrid->GetRowCount() > 1);
            }
        } else if (mActiveGrid == mCell2) {
            player = mBenchPlayers[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer2(mBenchPlayers[row]);
                mPlayerInfoBar->ShowArrows(1, mActiveGrid->GetRowCount() > 1);
            }
        }
    }
    if (!cFESettings::Get()->IsFranchise())
        mTeamSpin->SetEnabled(!IsPlayerInfoShown());
    UpdateNavBar();
    mPlayerInfoBar->SelectSide(mActiveGrid == mCell1 ? 0 : 1, false);
    ShowSelectedPlayer();
    return true;
}

// Moves up in the list that is in use and shows the player there.
bool cFELineupDefense::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFELineupDefense::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFELineupDefense::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFELineupDefense::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the fielders.
bool cFELineupDefense::OnLeft(int pad) {
    if (mActiveGrid != mCell1)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mCell1);
    ShowSelectedPlayer();
    return false;
}

// Goes over to the bench.
bool cFELineupDefense::OnRight(int pad) {
    if (mActiveGrid != mCell2)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mCell2);
    ShowSelectedPlayer();
    return false;
}

// Turns the team back.
bool cFELineupDefense::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFELineupDefense::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFELineupDefense::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFELineupDefense::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Turns back the league and shows its teams.
bool cFELineupDefense::OnPrevious2(int pad) {
    mLeagueSpin->OnPrevious(true);
    OnLeagueChanged();
    ShowSelectedPlayer();
    return true;
}

// Stops turning back the league.
bool cFELineupDefense::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    OnLeagueChanged();
    return true;
}

// Turns on the league and shows its teams.
bool cFELineupDefense::OnNext2(int pad) {
    mLeagueSpin->OnNext(true);
    OnLeagueChanged();
    ShowSelectedPlayer();
    return true;
}

// Stops turning on the league.
bool cFELineupDefense::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    OnLeagueChanged();
    return true;
}

// Gives the team logo and name the chosen league, and shows the team that is then selected.
void cFELineupDefense::OnLeagueChanged() {
    int league = mLeagueList->GetIndex();
    mTeamLogo->SetLeague(league, true);
    mTeamName->SetLeague(league, true);
    ShowTeam(mTeamLogo->GetTeam());
}

// Offers the buttons that fit the selected row and what is picked already.
void cFELineupDefense::UpdateNavBar() {
    mNavBar->AddBack();
    if (IsPlayerInfoShown()) {
        mNavBar->Remove(0);
    } else {
        bool canSwap = false;
        if (mPick1 != -1) {
            canSwap = true;
        } else if (mPick2 != -1) {
            canSwap = mActiveGrid != mCell2;
        }
        if (canSwap)
            mNavBar->Add(0, 3602);
        else
            mNavBar->Add(0, 16);
        bool isPicked = (mActiveGrid == mCell1 && mPick1 == mActiveGrid->GetRow()) ||
                        (mActiveGrid == mCell2 && mPick2 == mActiveGrid->GetRow());
        if (isPicked)
            mNavBar->Add(0, 15255);
    }
    if (mCanChangeLineup && !IsPlayerInfoShown())
        mNavBar->Add(2, 3600);
    else
        mNavBar->Remove(2);
    mNavBar->Add(3, IsActivePlayerShown() ? 14242 : 6703);
    if ((mActiveGrid == mCell2 && !mBenchPlayers[mActiveGrid->GetRow()]) ||
        (mActiveGrid == mCell1 && !mFielders[mActiveGrid->GetRow()])) {
        mNavBar->Remove(3);
        if (mActiveGrid == mCell2)
            mNavBar->Remove(0);
    }
}

// Shows the card of the selected player, with the logo of the team.
void cFELineupDefense::ShowSelectedPlayer() {
    unsigned int player = 0;
    if (mActiveGrid == mCell1) {
        player = mFielders[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !mIsFranchise, 0);
    } else if (mActiveGrid == mCell2) {
        player = mBenchPlayers[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !mIsFranchise, 0);
    }
    if (player && !IsAllStarTeam(mTeam))
        mBatPitchInfo->Get("TEAMLOGO", true)->AsShapeList()->SelectValue(mTeam);
}

// Another team or league was chosen: shows that team and its selected player.
void cFELineupDefense::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        ShowTeam(mTeamName->GetTeam());
    } else if (spin == mLeagueSpin) {
        int league = mLeagueList->GetIndex();
        mTeamLogo->SetLeague(league, true);
        mTeamName->SetLeague(league, true);
        ShowTeam(mTeamLogo->GetTeam());
    }
    ShowSelectedPlayer();
}

// Shows the given team and its selected player.
void cFELineupDefense::Unk230(int league, int team) {
    ShowTeam(team);
    ShowSelectedPlayer();
}

// A pick with the pointer: goes over to the list it is in, and picks the player there when that
// does not clash with the player who is picked already.
bool cFELineupDefense::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell1) {
        if ((mPick1 == -1 && mPick2 == -1) || mPick1 == row)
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
bool cFELineupDefense::Unk258(cFEElement* element, int cell, int row, int column) {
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

// Shows a team from the top of its lists. Only a team of an organization that plays in a franchise
// lets the league be changed.
void cFELineupDefense::ShowTeam(unsigned int team) {
    mTeam = team;
    mTeamLogo->SelectTeam(team, true);
    mTeamName->SelectTeam(team, true);
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
    bool isFranchise = lbl_8061930C->ReadPayloadValueByKey(
                           ORG_IS_FRANCHISE, lbl_8061930C->GetOrganization(team)) != 0;
    topBar->LockLeague(!isFranchise);
    mLeagueSpin->SetEnabled(isFranchise);
    mLeagueSpin->SetArrowsVisible(isFranchise);
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
}

// Shows another line-up of the team, from the top, with neither list lit.
void cFELineupDefense::SetLineup(int lineup) {
    mLineup = lineup;
    mLineupList->SetIndex(lineup);
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFELineupDefense::SetActiveGrid(cFEGridGroup* grid) {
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

// Drops the picks and fills both lists: the fielders of the lineup by position, with the designated
// hitter in the two lineups that have one, and the healthy hitters who are not in the lineup. The
// selected row stays selected if it is still there.
void cFELineupDefense::UpdateLists() {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int team = mTeam;
    unsigned int lineup = mLineup;
    mFielders[0] = 0;
    mBenchPlayers[0] = 0;
    if (mPick1 != -1) {
        mCell1->SetCellSelected(mPick1, 1, false);
        mPick1 = -1;
    }
    if (mPick2 != -1) {
        mCell2->SetCellSelected(mPick2, 1, false);
        mPick2 = -1;
    }
    bool hasDesignatedHitter = false;
    int selected = mActiveGrid->GetRow();
    cFEGridGroup* grid = mCell1;
    if (lineup == LINEUP_DH_VS_RIGHT || lineup == LINEUP_DH_VS_LEFT) {
        hasDesignatedHitter = true;
        grid->SetRowCount(10, false);
    } else {
        grid->SetRowCount(9, false);
    }
    grid->Init();
    unsigned short name[40];
    int row = 0;
    unsigned int i;
    for (i = 0; i < 10; ++i) {
        int position = sPositions[i];
        if (position != POSITION_DESIGNATED_HITTER || hasDesignatedHitter) {
            char string[100];
            unsigned int player = tables->GetFielder(team, lineup, position);
            mFielders[row] = player;
            sprintf(string, "%s", GetLineupPositionName(position));
            grid->SetCellText(row, 0, string, FEELEMENT_TEXT);
            if (player) {
                FormatPlayerName(name, player, FENAME_INITIAL);
                grid->SetCellText(row, 1, name, FEELEMENT_TEXT);
            } else {
                grid->SetCellText(row, 1, lbl_8061977C->GetText(14325), FEELEMENT_TEXT);
            }
            if (player) {
                int hand = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, player);
                grid->SetCellText(row, 2, lbl_8061977C->GetText(GetHandTextId(hand)),
                                  FEELEMENT_TEXT);
            } else {
                grid->SetCellText(row, 2, "", FEELEMENT_TEXT);
            }
            if (player) {
                sprintf(string, "%d%%", tables->GetFreshness(player));
                grid->SetCellText(row, 3, string, FEELEMENT_TEXT);
            } else {
                grid->SetCellVisible(row, 3, false);
            }
            bool isEnabled = position != POSITION_PITCHER;
            for (int column = 0; column < grid->GetColumnCount(); ++column)
                grid->SetCellEnabled(row, column, isEnabled);
            ++row;
        }
    }
    cPlayerList<40> players;
    ListHittersOnBench(&players, mTeam, mLineup);
    RemoveInjuredPlayers(&players, 0);
    grid = mCell2;
    grid->SetRowCount(players.GetCount(), false);
    grid->Init();
    for (i = 0; i < players.GetCount(); ++i) {
        char string[100];
        unsigned int player = players.Get();
        mBenchPlayers[i] = player;
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        grid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        grid->SetCellText(i, 1, name, FEELEMENT_TEXT);
        int hand = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, player);
        grid->SetCellText(i, 2, lbl_8061977C->GetText(GetHandTextId(hand)), FEELEMENT_TEXT);
        sprintf(string, "%d%%", tables->GetFreshness(player));
        grid->SetCellText(i, 3, string, FEELEMENT_TEXT);
        players.Step();
    }
    grid->SetHighlighted(true);
    SetActiveGrid(mActiveGrid);
    if (selected >= 0 && selected < mActiveGrid->GetRowCount())
        mActiveGrid->SetRow(selected);
    ShowSelectedPlayer();
    if (mPlayerInfoBar->GetPlayer1())
        mPlayerInfoBar->SetPlayer1(mFielders[mActiveGrid->GetRow()]);
    if (mPlayerInfoBar->GetPlayer2())
        mPlayerInfoBar->SetPlayer2(mBenchPlayers[mActiveGrid->GetRow()]);
}

// Picks a fielder to be swapped. With a player of the bench picked already, the two change places;
// with another fielder, those two do. Picking the same fielder again puts the fielder back.
void cFELineupDefense::PickFromList1(int row) {
    FrontendAudio::Get()->Play(163);
    if (mPick1 == -1) {
        if (mPick2 == -1) {
            mPick1 = row;
            mCell1->SetCellSelected(row, 1, true);
        } else {
            SwapWithBench(row, mPick2);
        }
    } else if (row == mPick1) {
        mCell1->SetCellSelected(row, 1, false);
        mPick1 = -1;
    } else {
        mCell1->SetCellSelected(mPick1, 1, false);
        SwapFielders(row, mPick1);
        mPick1 = -1;
        UpdateLists();
    }
}

// Picks a player of the bench to come in. With a fielder picked already, the two change places.
// Picking the same player again puts the player back. A row without a player does nothing.
void cFELineupDefense::PickFromList2(int row) {
    FrontendAudio::Get()->Play(163);
    if (mPick2 == -1) {
        if (mPick1 == -1) {
            if (mBenchPlayers[row]) {
                mPick2 = row;
                mCell2->SetCellSelected(row, 1, true);
            }
        } else if (mBenchPlayers[row]) {
            SwapWithBench(mPick1, row);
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

// Puts a player of the bench in the field for one of the fielders. In the second list it is the row
// of mPick1 that loses its mark, not that of mPick2.
void cFELineupDefense::SwapWithBench(int fielder, int player) {
    cDatabaseTableManager* tables = lbl_8061930C;
    int position = sPositions[fielder];
    unsigned int benchPlayer = mBenchPlayers[player];
    if (position != POSITION_PITCHER) {
        mCell1->SetCellSelected(mPick1, 1, false);
        mCell2->SetCellSelected(mPick1, 1, false);
        tables->SetFielder(mTeam, mLineup, position, benchPlayer);
        mPick1 = -1;
        mPick2 = -1;
        UpdateLists();
    }
}

// Gives two fielders each other's position, in the field and in the batting order.
void cFELineupDefense::SwapFielders(int from, int to) {
    cDatabaseTableManager* tables = lbl_8061930C;
    const int positions[2] = { sPositions[from], sPositions[to] };
    int places[2];
    unsigned int player1 = tables->GetFielder(mTeam, mLineup, positions[0]);
    unsigned int player2 = tables->GetFielder(mTeam, mLineup, positions[1]);
    tables->SetFielder(mTeam, mLineup, positions[0], player2);
    tables->SetFielder(mTeam, mLineup, positions[1], player1);
    int count = tables->CountBatters(mTeam, mLineup);
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < count; ++j) {
            if (tables->GetBatterPosition(mTeam, mLineup, j) == positions[i])
                places[i] = j;
        }
    }
    tables->SetBatterPosition(mTeam, mLineup, places[0], positions[1]);
    tables->SetBatterPosition(mTeam, mLineup, places[1], positions[0]);
}

// Whether the player information bar is open for the list that is used now.
bool cFELineupDefense::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFELineupDefense::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Asks the user what to do when a lineup of the team has nobody for a position.
bool cFELineupDefense::CheckLineups(unsigned int team) {
    if (lbl_8061930C->GetRosterProblem(team) != ROSTER_POSITION_OPEN)
        return true;
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    unsigned short text[1000];
    FormatRosterProblem(team, ROSTER_POSITION_OPEN, text);
    AppendText(text, lbl_8061977C->GetText(20288));
    mTeamToFix = team;
    popup->Set(this, OnLineupsAnswer, 0, text, 3, -1, 1, lbl_8061977C->GetText(17752),
               lbl_8061977C->GetText(19878), lbl_8061977C->GetText(20289), 0, 0, 0);
    popup->Open();
    return false;
}

// The user's answer: go back to the lineups, have them made, or leave the screen as they are.
void cFELineupDefense::OnLineupsAnswer(int choice, cFEMenuScreen* owner) {
    cFELineupDefense* screen = (cFELineupDefense*)owner;
    if (!choice)
        return;
    if (choice == 1) {
        if (!lbl_8061930C->GetOrganization(screen->mTeamToFix))
            fn_8055F5A0(screen->mTeamToFix);
        else
            fn_8055EAFC(screen->mTeamToFix);
        screen->UpdateLists();
        screen->ShowSelectedPlayer();
        screen->UpdateNavBar();
    } else if (choice == 2) {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, screen);
    }
}
