#include "common/frontend/screens/felineupbatting.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/databasecolumns.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/picklist.h"
#include "common/database/playerlists.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/febatpitchinfo.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/audio/audio.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFELineupBatting::cFELineupBatting(const char* name, bool visible, bool enabled, int x, int y,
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
    mEmptyRow = 0;
    mCanChangeLineup = false;
    mTeamToFix = 0;
    mIsFranchise = true;
}

// Finds the parts of the screen, shows the user's team, and picks the player it was opened for.
void cFELineupBatting::OnEnter() {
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
    mTeamLogo->SetFollowsOrganization(1);
    mTeamName->SetFollowsOrganization(1);
    mLineupList = Get("LINEUPTL", true)->AsTextList();
    mLeagueList = Get("LEAGUE", true)->AsTextList();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mBatPitchInfo = (cFEBatPitchInfo*)cFEManager::Get()->GetScreen("BATPITCHINFO");
    bool isFixed = cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_DISALLOW_LINEUP_CHANGE);
    mCanChangeLineup = !isFixed;
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, true,
                                !mIsFranchise);
    // The bar has no page with this title, so it stays where it is.
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_LEFT, 9281);
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9281);
    Get("LINEUPGROUP", true)->SetVisible(true);
    Get("DEFENSETITLE", true)->SetVisible(false);
    Get("DEFENSESUB", true)->SetVisible(false);
    Get("BATTINGORDERTIT", true)->SetVisible(true);
    Get("PITCHINGROTTITL", true)->SetVisible(false);
    Get("PINCHHITTITLE", true)->SetVisible(false);
    Get("PINCHRUNTITLE", true)->SetVisible(false);
    PlaceTitle(Get("BATTINGORDERTIT", true)->AsText(), Get("UNDERSCORE", true)->AsShape());
    bool isFranchise = cFESettings::Get()->IsFranchise();
    Get("SPINLIST", true)->SetVisible(!isFranchise);
    Get("SPINLIST", true)->SetEnabled(!isFranchise);
    mLineupList->SetVisible(true);
    unsigned int team;
    if (isFranchise)
        team = cFESettings::Get()->mData.GetLevelTeam();
    else
        team = cFESettings::GetUserTeamKey();
    int lineup = cFESettings::Get()->mData.mUnk4C0;
    mPick1 = -1;
    mPick2 = -1;
    mActiveGrid = mCell1;
    ShowTeam(team);
    SetLineup(lineup);
    mLeagueList->SetIndex(gDatabase->GetTeamLevel(team));
    mNavBar->Attach(this);
    UpdateNavBar();
    if (cFESettings::Get()->mData.mUnk590) {
        unsigned int player = cFESettings::Get()->mData.mUnk594;
        for (int i = 0; i < MAX_ROSTER_PLAYERS && player; ++i) {
            if (mPlayers1[i] == player) {
                mCell1->SetRow(i);
                mCell1->SetHighlighted(true);
                mCell2->SetHighlighted(false);
                PickFromList1(i);
                player = 0;
            }
        }
        for (int i = 0; i < MAX_ROSTER_PLAYERS && player; ++i) {
            if (mPlayers2[i] == player) {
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
void cFELineupBatting::Update() {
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
        } else if (mActiveGrid == mCell2) {
            if (mPlayerInfoBar->GetPlayer2() != mPlayers2[mActiveGrid->GetRow()])
                mPlayerInfoBar->SetPlayer2(mPlayers2[mActiveGrid->GetRow()]);
        }
    }
    UpdateNavBar();
    if (!cFESettings::Get()->IsFranchise() && mTeamSpin->mEnabled != !IsPlayerInfoShown())
        mTeamSpin->SetEnabled(!IsPlayerInfoShown());
}

// Picks the selected player: the second pick swaps him with the first.
bool cFELineupBatting::OnAccept(int pad) {
    if (IsPlayerInfoShown() == 1)
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mCell1) {
        PickFromList1(row);
    } else if (mActiveGrid == mCell2 && mActiveGrid->GetRowCount() > 0) {
        PickFromList2(row);
    }
    return true;
}

// Leaves the screen, unless a lineup of the team or of one of its farm teams is incomplete and the
// user has to answer for it first.
bool cFELineupBatting::OnBack(int pad) {
    cDatabaseTableManager* tables = gDatabase;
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

// Goes on to the next of the team's batting orders.
bool cFELineupBatting::OnButton2(int pad) {
    if (!mCanChangeLineup || IsPlayerInfoShown() == 1)
        return false;
    FrontendAudio::Get()->Play(163);
    mLineupList->Next();
    SetLineup(mLineupList->GetIndex());
    ShowSelectedPlayer();
    return true;
}

// Opens or closes the player information bar for the selected player.
bool cFELineupBatting::OnButton3(int pad) {
    if (IsActivePlayerShown() == 1) {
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
    if (!cFESettings::Get()->IsFranchise())
        mTeamSpin->SetEnabled(!IsPlayerInfoShown());
    UpdateNavBar();
    mPlayerInfoBar->SelectSide(mActiveGrid == mCell1 ? 0 : 1, false);
    ShowSelectedPlayer();
    return true;
}

// Moves up in the list that is in use and shows the player there.
bool cFELineupBatting::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFELineupBatting::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFELineupBatting::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFELineupBatting::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the batting order.
bool cFELineupBatting::OnLeft(int pad) {
    if (mActiveGrid != mCell1)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mCell1);
    ShowSelectedPlayer();
    return false;
}

// Goes over to the bench, when somebody is on it.
bool cFELineupBatting::OnRight(int pad) {
    if (mCell2->mEnabled) {
        if (mActiveGrid != mCell2)
            FrontendAudio::Get()->Play(156);
        SetActiveGrid(mCell2);
        ShowSelectedPlayer();
    }
    return false;
}

// Turns the team back.
bool cFELineupBatting::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFELineupBatting::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFELineupBatting::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFELineupBatting::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Turns back the league and shows its teams.
bool cFELineupBatting::OnPrevious2(int pad) {
    mLeagueSpin->OnPrevious(true);
    OnLeagueChanged();
    ShowSelectedPlayer();
    return true;
}

// Stops turning back the league.
bool cFELineupBatting::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    OnLeagueChanged();
    return true;
}

// Turns on the league and shows its teams.
bool cFELineupBatting::OnNext2(int pad) {
    mLeagueSpin->OnNext(true);
    OnLeagueChanged();
    ShowSelectedPlayer();
    return true;
}

// Stops turning on the league.
bool cFELineupBatting::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    OnLeagueChanged();
    return true;
}

// Gives the team logo and name the chosen league, and shows the team that is then selected.
void cFELineupBatting::OnLeagueChanged() {
    int league = mLeagueList->GetIndex();
    mTeamLogo->SetLeague(league, true);
    mTeamName->SetLeague(league, true);
    ShowTeam(mTeamLogo->GetTeam());
}

// Offers the buttons that fit the selected row and what is picked already.
void cFELineupBatting::UpdateNavBar() {
    mNavBar->AddBack();
    if (IsPlayerInfoShown()) {
        mNavBar->Remove(0);
    } else {
        bool canSwap = (mPick1 != -1 || mPick2 != -1) &&
                       (mActiveGrid == mCell1 ||
                        (mActiveGrid == mCell2 && mPick1 != -1 && mActiveGrid->GetRowCount() > 0));
        if (canSwap)
            mNavBar->Add(0, 3602);
        else if (mActiveGrid == mCell1 || mCell2->GetRowCount() > 0)
            mNavBar->Add(0, 16);
        else
            mNavBar->Remove(0);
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
    if ((mActiveGrid == mCell2 && !mPlayers2[mActiveGrid->GetRow()]) ||
        (mActiveGrid == mCell1 && !mPlayers1[mActiveGrid->GetRow()])) {
        mNavBar->Remove(3);
        if (mActiveGrid == mCell2)
            mNavBar->Remove(0);
    }
}

// Shows the card of the selected player, with the logo of the team.
void cFELineupBatting::ShowSelectedPlayer() {
    unsigned int player = 0;
    if (mActiveGrid == mCell1) {
        player = mPlayers1[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !mIsFranchise, 1);
    } else if (mActiveGrid == mCell2) {
        player = mPlayers2[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !mIsFranchise, 1);
    }
    if (player && !IsAllStarTeam(mTeam))
        mBatPitchInfo->Get("TEAMLOGO", true)->AsShapeList()->SelectValue(mTeam);
}

// Another team or league was chosen: shows that team and its selected player.
void cFELineupBatting::OnSpin(cFESpinGroup* spin, bool next) {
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
void cFELineupBatting::OnTopBarChange(int league, int team) {
    ShowTeam(team);
    ShowSelectedPlayer();
}

// A pick with the pointer: goes over to the list it is in, and picks the player there when that
// does not clash with the player who is picked already.
bool cFELineupBatting::OnPointer(cFEElement* element, int cell, int row, int column) {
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
bool cFELineupBatting::OnRightClick(cFEElement* element, int cell, int row, int column) {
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
void cFELineupBatting::ShowTeam(unsigned int team) {
    mTeam = team;
    mTeamLogo->SelectTeam(team, true);
    mTeamName->SelectTeam(team, true);
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
    bool isFranchise = gDatabase->ReadPayloadValueByKey(
                           ORG_IS_FRANCHISE, gDatabase->GetOrganization(team)) != 0;
    topBar->LockLeague(!isFranchise);
    mLeagueSpin->SetEnabled(isFranchise);
    mLeagueSpin->SetArrowsVisible(isFranchise);
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
}

// Shows another line-up of the team, from the top, with neither list lit.
void cFELineupBatting::SetLineup(int lineup) {
    mLineup = lineup;
    mLineupList->SetIndex(lineup);
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFELineupBatting::SetActiveGrid(cFEGridGroup* grid) {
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

// Drops the picks and fills both lists: the batting order with each player's position in the field,
// and the healthy hitters who are not in it. The selected row stays selected if it is still there.
void cFELineupBatting::UpdateLists() {
    cDatabaseTableManager* tables = gDatabase;
    unsigned int team = mTeam;
    unsigned int lineup = mLineup;
    mPlayers1[0] = 0;
    mPlayers2[0] = 0;
    if (mPick1 != -1) {
        mCell1->SetCellSelected(mPick1, 1, false);
        mPick1 = -1;
    }
    if (mPick2 != -1) {
        mCell2->SetCellSelected(mPick2, 1, false);
        mPick2 = -1;
    }
    int selected = mActiveGrid->GetRow();
    unsigned int batterCount = tables->CountBatters(team, lineup);
    cFEGridGroup* grid = mCell1;
    grid->SetRowCount(batterCount, false);
    grid->Init();
    unsigned short name[40];
    unsigned short shortName[40];
    for (unsigned int i = 0; i < batterCount; ++i) {
        char string[100];
        int column = 0;
        int position = tables->GetBatterPosition(team, lineup, i);
        unsigned int player = tables->GetFielder(team, lineup, position);
        mPlayers1[i] = player;
        sprintf(string, "%s", GetLineupPositionName(position));
        grid->SetCellText(i, column++, string, FEELEMENT_TEXT);
        if (player) {
            if (!position) {
                FormatPlayerName(shortName, player, FENAME_INITIAL);
                USTR_sprintf(name, gLocale->GetText(14578), shortName);
            } else {
                FormatPlayerName(name, player, FENAME_INITIAL);
            }
            grid->SetCellText(i, column++, name, FEELEMENT_TEXT);
        } else {
            grid->SetCellText(i, column++, gLocale->GetText(14325), FEELEMENT_TEXT);
        }
        if (player) {
            int hand = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, player);
            grid->SetCellText(i, column++, gLocale->GetText(GetHandTextId(hand)),
                              FEELEMENT_TEXT);
        } else {
            grid->SetCellText(i, column++, "", FEELEMENT_TEXT);
        }
        if (player) {
            sprintf(string, "%d%%", tables->GetFreshness(player));
            grid->SetCellText(i, column, string, FEELEMENT_TEXT);
        } else {
            grid->SetCellVisible(i, column, false);
        }
    }
    grid->SetHighlighted(true);

    cPlayerList<40> players;
    ListHittersNotBatting(&players, mTeam, mLineup);
    RemoveInjuredPlayers(&players, 0);
    grid = mCell2;
    grid->SetRowCount(players.GetCount(), false);
    grid->Init();
    for (unsigned int i = 0; i < players.GetCount(); ++i) {
        char string[100];
        unsigned int player = players.Get();
        mPlayers2[i] = player;
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        grid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        grid->SetCellText(i, 1, name, FEELEMENT_TEXT);
        int hand = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, player);
        grid->SetCellText(i, 2, gLocale->GetText(GetHandTextId(hand)), FEELEMENT_TEXT);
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
        mPlayerInfoBar->SetPlayer1(mPlayers1[mActiveGrid->GetRow()]);
    if (mPlayerInfoBar->GetPlayer2())
        mPlayerInfoBar->SetPlayer2(mPlayers2[mActiveGrid->GetRow()]);
}

// Picks a place in the batting order, puts the player back when it is the same one again, or
// changes the places of two players. With an empty place picked the bench cannot be used.
void cFELineupBatting::PickFromList1(int row) {
    cDatabaseTableManager* tables = gDatabase;
    FrontendAudio::Get()->Play(163);
    if (mPick1 == -1) {
        if (mPick2 == -1) {
            mPick1 = row;
            mCell1->SetCellSelected(row, 1, true);
            if (!tables->GetBatterPosition(mTeam, mLineup, mPick1))
                mCell2->SetEnabled(false);
        } else {
            SwapPlayers(row, mPick2);
        }
    } else {
        if (!mCell2->mEnabled)
            mCell2->SetEnabled(true);
        if (row == mPick1) {
            mCell1->SetCellSelected(row, 1, false);
            mPick1 = -1;
        } else {
            mCell1->SetCellSelected(mPick1, 1, false);
            mCell1->SetRowEnabled(mEmptyRow, true);
            unsigned int position1 = tables->GetBatterPosition(mTeam, mLineup, row);
            unsigned int position2 = tables->GetBatterPosition(mTeam, mLineup, mPick1);
            tables->SetBatterPosition(mTeam, mLineup, row, position2);
            tables->SetBatterPosition(mTeam, mLineup, mPick1, position1);
            mPick1 = -1;
            UpdateLists();
        }
    }
}

// Picks a player from the bench, puts the player back when it is the same one again, or swaps with
// the player who is already picked in the batting order. The empty places of the order cannot be
// selected meanwhile; the last of them is kept, to be selected again.
void cFELineupBatting::PickFromList2(int row) {
    FrontendAudio::Get()->Play(163);
    if (mPick2 == -1) {
        if (mPick1 == -1) {
            mPick2 = row;
            mCell2->SetCellSelected(row, 1, true);
            int count = gDatabase->CountBatters(mTeam, mLineup);
            for (int i = 0; i < count; i++) {
                if (!gDatabase->GetBatterPosition(mTeam, mLineup, i)) {
                    mCell1->SetRowEnabled(i, false);
                    SetActiveGrid(mCell2);
                    mEmptyRow = i;
                }
            }
        } else {
            SwapPlayers(mPick1, row);
        }
    } else if (row == mPick2) {
        mCell2->SetCellSelected(row, 1, false);
        mPick2 = -1;
        mCell1->SetRowEnabled(mEmptyRow, true);
        mCell1->SetRow(mEmptyRow);
        SetActiveGrid(mCell2);
    } else {
        mCell2->SetCellSelected(mPick2, 1, false);
        mPick2 = row;
        mCell2->SetCellSelected(row, 1, true);
    }
}

// Puts a player of the bench in the field for the player at a place in the batting order. Nothing
// happens at an empty place. In the second list it is the row of mPick1 that loses its mark, not
// that of mPick2.
void cFELineupBatting::SwapPlayers(int row1, int row2) {
    cDatabaseTableManager* tables = gDatabase;
    unsigned int position = tables->GetBatterPosition(mTeam, mLineup, row1);
    unsigned int player = mPlayers2[row2];
    if (position) {
        mCell1->SetCellSelected(mPick1, 1, false);
        mCell2->SetCellSelected(mPick1, 1, false);
        tables->SetFielder(mTeam, mLineup, position, player);
        mPick1 = -1;
        mPick2 = -1;
        UpdateLists();
    }
}

// Whether the player information bar is open for the list that is used now.
bool cFELineupBatting::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFELineupBatting::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Asks the user what to do when a lineup of the team has nobody for a position.
bool cFELineupBatting::CheckLineups(unsigned int team) {
    if (gDatabase->GetRosterProblem(team) != ROSTER_POSITION_OPEN)
        return true;
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    unsigned short text[1000];
    FormatRosterProblem(team, ROSTER_POSITION_OPEN, text);
    AppendText(text, gLocale->GetText(20288));
    mTeamToFix = team;
    popup->Set(this, OnLineupsAnswer, 0, text, 3, -1, 1, gLocale->GetText(17752),
               gLocale->GetText(19878), gLocale->GetText(20289), 0, 0, 0);
    popup->Open();
    return false;
}

// The user's answer: go back to the lineups, have them made, or leave the screen as they are.
void cFELineupBatting::OnLineupsAnswer(int choice, cFEMenuScreen* owner) {
    cFELineupBatting* screen = (cFELineupBatting*)owner;
    if (!choice)
        return;
    if (choice == 1) {
        if (!gDatabase->GetOrganization(screen->mTeamToFix))
            RebuildTeam(screen->mTeamToFix);
        else
            FixRosters(screen->mTeamToFix);
        screen->UpdateLists();
        screen->ShowSelectedPlayer();
        screen->UpdateNavBar();
    } else if (choice == 2) {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, screen);
    }
}
