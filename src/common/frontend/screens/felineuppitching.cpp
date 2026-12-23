#include "common/frontend/screens/felineuppitching.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/databasecolumns.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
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

// Fills the open places in the lineups and the pitching staff of a team.
extern "C" void fn_80562E34(unsigned int team);

// Starts with nothing looked up or chosen.
cFELineupPitching::cFELineupPitching(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
    mLineup = 0;
    mCell1 = 0;
    mCell2 = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mLineupGroup = 0;
    mLineupList = 0;
    mLeagueList = 0;
    mNavBar = 0;
    mPlayerInfoBar = 0;
    mBatPitchInfo = 0;
    mActiveGrid = 0;
    mPick1 = -1;
    mPick2 = -1;
    mTeamToFix = 0;
    mCanChangeTeam = true;
    mIsFranchise = true;
    mUpdateBackend = false;
}

// Finds the parts of the screen, shows the user's team, and picks the player it was opened for.
void cFELineupPitching::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_IS_IN_DAILY_LOOP) {
        mCanChangeTeam = false;
        ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->LockLeague(true);
    } else {
        mCanChangeTeam = true;
    }
    mIsFranchise = cFESettings::Get()->IsFranchise();
    mUpdateBackend = (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_UPDATE_BACKEND) != 0;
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
    mLineupGroup = Get("LINEUPGROUP", true)->AsGroup();
    mLineupList = Get("LINEUPTL", true)->AsTextList();
    mLeagueList = Get("LEAGUE", true)->AsTextList();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mBatPitchInfo = (cFEBatPitchInfo*)cFEManager::Get()->GetScreen("BATPITCHINFO");
    mPlayerInfoBar->ShowPlayers(0, 0, 0, 1, 0, 0, 1, 1, 1, !mIsFranchise);
    mPlayerInfoBar->SetPage(0, 3202);
    mPlayerInfoBar->SetPage(1, 3202);
    Get("DEFENSETITLE", true)->SetVisible(false);
    Get("DEFENSESUB", true)->SetVisible(false);
    Get("BATTINGORDERTIT", true)->SetVisible(false);
    Get("PITCHINGROTTITL", true)->SetVisible(true);
    Get("PINCHHITTITLE", true)->SetVisible(false);
    Get("PINCHRUNTITLE", true)->SetVisible(false);
    PlaceTitle(Get("PITCHINGROTTITL", true)->AsText(), Get("UNDERSCORE", true)->AsShape());
    bool isFranchise = cFESettings::Get()->IsFranchise();
    Get("SPINLIST", true)->SetVisible(!isFranchise);
    Get("SPINLIST", true)->SetEnabled(!isFranchise);
    mLineupGroup->SetVisible(false);
    mLineupList->SetVisible(false);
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

// With five starters the first of them takes the pitcher's place in all four lineups. The game that
// is being played gets the new pitching staff when the screen was opened to change it.
void cFELineupPitching::OnExit() {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (tables->CountStarters(mTeam) == 5) {
        unsigned int starter = tables->GetStarter(mTeam, 0);
        for (int i = 0; i < 4; ++i)
            tables->SetFielder(mTeam, i, POSITION_PITCHER, starter);
    }
    if (mUpdateBackend == true) {
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            cInGameTeam& team = lbl_806192E0->mGames[0]->mGame.mState->mTeams[side];
            if (team.mRecord.mKey == mTeam)
                team.LoadPitchingStaff();
        }
    }
}

// Keeps both lists on the column with the names, and the player information bar on the selected
// player. The team cannot be changed while that bar is open.
void cFELineupPitching::Update() {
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

// Picks the selected player of one of the two lists.
bool cFELineupPitching::OnAccept(int pad) {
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

// Leaves the screen, unless the team or one of its farm teams is short of pitchers and the
// user has to answer for it first.
bool cFELineupPitching::OnBack(int pad) {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (!cSeason::Get()->IsOffseason()) {
        if (!CheckPitchers(mTeam))
            return true;
        unsigned int organization = tables->GetOrganization(mTeam);
        if (tables->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
            if (!CheckPitchers(mTeam) ||
                !CheckPitchers(tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization)) ||
                !CheckPitchers(tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization)) ||
                !CheckPitchers(tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization)) ||
                !CheckPitchers(tables->ReadPayloadIntByKey(ORG_TEAM_A, organization)))
                return true;
        }
    }
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name, this);
    return true;
}

// Opens or closes the player information bar for the selected player. While it is open the empty
// places cannot be selected.
bool cFELineupPitching::OnButton3(int pad) {
    if (IsActivePlayerShown()) {
        FrontendAudio::Get()->Play(163);
        if (mActiveGrid == mCell1) {
            mPlayerInfoBar->SetPlayer1(0);
            EnableEmptyRows1(true);
        } else if (mActiveGrid == mCell2) {
            mPlayerInfoBar->SetPlayer2(0);
            EnableEmptyRows2(true);
        }
    } else {
        int row = mActiveGrid->GetRow();
        unsigned int player;
        if (mActiveGrid == mCell1) {
            player = mPlayers1[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer1(player);
                mPlayerInfoBar->ShowArrows(0, mActiveGrid->GetRowCount() > 1);
                EnableEmptyRows1(false);
            }
        } else if (mActiveGrid == mCell2) {
            player = mPlayers2[row];
            if (player) {
                int count = 0;
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer2(mPlayers2[row]);
                EnableEmptyRows2(false);
                for (int i = 0; i < mCell2->GetRowCount(); ++i) {
                    if (mPlayers2[i]) {
                        ++count;
                        if (count > 1)
                            break;
                    }
                }
                mPlayerInfoBar->ShowArrows(1, count > 1);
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
bool cFELineupPitching::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFELineupPitching::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFELineupPitching::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFELineupPitching::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the first list.
bool cFELineupPitching::OnLeft(int pad) {
    if (mActiveGrid != mCell1)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mCell1);
    ShowSelectedPlayer();
    return false;
}

// Goes over to the second list.
bool cFELineupPitching::OnRight(int pad) {
    if (mActiveGrid != mCell2)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mCell2);
    ShowSelectedPlayer();
    return false;
}

// Turns the team back.
bool cFELineupPitching::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFELineupPitching::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFELineupPitching::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFELineupPitching::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Turns back the league, when the team can be changed, and shows its teams.
bool cFELineupPitching::OnPrevious2(int pad) {
    if (mCanChangeTeam) {
        mLeagueSpin->OnPrevious(true);
        OnLeagueChanged();
        ShowSelectedPlayer();
    }
    return true;
}

// Stops turning back the league.
bool cFELineupPitching::OnPrevious2Released(int pad) {
    if (mCanChangeTeam) {
        mLeagueSpin->OnPreviousReleased();
        OnLeagueChanged();
    }
    return true;
}

// Turns on the league, when the team can be changed, and shows its teams.
bool cFELineupPitching::OnNext2(int pad) {
    if (mCanChangeTeam) {
        mLeagueSpin->OnNext(true);
        OnLeagueChanged();
        ShowSelectedPlayer();
    }
    return true;
}

// Stops turning on the league.
bool cFELineupPitching::OnNext2Released(int pad) {
    if (mCanChangeTeam) {
        mLeagueSpin->OnNextReleased();
        OnLeagueChanged();
    }
    return true;
}

// Gives the team logo and name the chosen league, and shows the team that is then selected.
void cFELineupPitching::OnLeagueChanged() {
    int league = mLeagueList->GetIndex();
    mTeamLogo->SetLeague(league, true);
    mTeamName->SetLeague(league, true);
    ShowTeam(mTeamLogo->GetTeam());
}

// Offers the buttons that fit the selected row and what is picked already. Two places of the
// bullpen with the same role cannot be swapped, and the closer cannot leave the place empty.
void cFELineupPitching::UpdateNavBar() {
    mNavBar->AddBack();
    if (IsPlayerInfoShown()) {
        mNavBar->Remove(0);
    } else {
        if (mPick1 == -1 && mPick2 == -1) {
            mNavBar->Add(0, 16);
        } else {
            bool canSwap = true;
            int picked = mPick2;
            if (picked != -1 && mActiveGrid == mCell2) {
                int row = mActiveGrid->GetRow();
                int firstRows[] = { 0, 3, 7, 9, 10 };
                if (picked == firstRows[3] && !mPlayers2[row]) {
                    canSwap = false;
                } else {
                    for (int i = 0; i < 4; ++i) {
                        if (row >= firstRows[i] && picked >= firstRows[i] &&
                            row < firstRows[i + 1] && picked < firstRows[i + 1])
                            canSwap = false;
                    }
                }
            }
            if (canSwap)
                mNavBar->Add(0, 3602);
            else
                mNavBar->Remove(0);
        }
        bool isPicked = (mActiveGrid == mCell1 && mPick1 == mActiveGrid->GetRow()) ||
                        (mActiveGrid == mCell2 && mPick2 == mActiveGrid->GetRow());
        if (isPicked)
            mNavBar->Add(0, 15255);
    }
    mNavBar->Add(3, IsActivePlayerShown() ? 14242 : 6703);
    if ((mActiveGrid == mCell2 && !mPlayers2[mActiveGrid->GetRow()]) ||
        (mActiveGrid == mCell1 && !mPlayers1[mActiveGrid->GetRow()])) {
        mNavBar->Remove(3);
        if (mPick1 != -1 || mPick2 == -1)
            mNavBar->Remove(0);
    }
}

// Shows the card of the selected player, with the logo of the team.
void cFELineupPitching::ShowSelectedPlayer() {
    unsigned int player = 0;
    if (mActiveGrid == mCell1) {
        player = mPlayers1[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !mIsFranchise, 0);
    } else if (mActiveGrid == mCell2) {
        player = mPlayers2[mActiveGrid->GetRow()];
        mBatPitchInfo->Show(player, 1, STATS_THIS_YEAR, !mIsFranchise, 0);
    }
    if (player && !IsAllStarTeam(mTeam))
        mBatPitchInfo->Get("TEAMLOGO", true)->AsShapeList()->SelectValue(mTeam);
}

// Another team or league was chosen: shows that team and its selected player.
void cFELineupPitching::OnSpin(cFESpinGroup* spin, bool next) {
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
void cFELineupPitching::Unk230(int league, int team) {
    ShowTeam(team);
    ShowSelectedPlayer();
}

// A pick with the pointer: goes over to the list it is in, and picks the player there when that
// does not clash with the player who is picked already.
bool cFELineupPitching::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell1) {
        if ((mPick1 == -1 && mPick2 == -1) || mPick1 == row)
            PickFromList1(row);
        SetActiveGrid(mCell1);
    } else if (element == mCell2) {
        if (mPick1 == -1 && (mPick2 == -1 || mPick2 == row))
            PickFromList2(row);
        SetActiveGrid(mCell2);
    }
    ShowSelectedPlayer();
    return false;
}

// The player information button of the pointer: selects the row and opens or closes the bar for it.
bool cFELineupPitching::Unk258(cFEElement* element, int cell, int row, int column) {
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

// Gives the pitchers of a team without a role one, and shows the team from the top of its lists.
// Only a team of an organization that plays in a franchise lets the league be changed.
void cFELineupPitching::ShowTeam(unsigned int team) {
    AssignPitchers(team);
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
void cFELineupPitching::SetLineup(int lineup) {
    mLineup = lineup;
    mLineupList->SetIndex(lineup);
    UpdateLists();
    mActiveGrid->SetRow(0);
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFELineupPitching::SetActiveGrid(cFEGridGroup* grid) {
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
    mActiveGrid = grid;
    grid->SetHighlighted(true);
    if (grid == mCell1) {
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mCell2) {
        mPlayerInfoBar->SelectSide(1, false);
    }
}

// Writes a pitcher into a row: the role, the name, the throwing hand and how fresh the pitcher is.
// An injured pitcher, or none, leaves the place open.
void cFELineupPitching::ShowPitcher(cDatabaseTableManager* tables, cFEGridGroup* grid,
                                    unsigned int player, unsigned int* players, int row,
                                    int role) {
    unsigned short name[40];
    bool isInjured = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player) > 0;
    if (isInjured)
        player = 0;
    players[row] = player;
    grid->SetCellText(row, 0, lbl_8061977C->GetText(role), FEELEMENT_TEXT);
    if (player) {
        char string[100];
        FormatPlayerName(name, player, FENAME_INITIAL);
        grid->SetCellText(row, 1, name, FEELEMENT_TEXT);
        int hand = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, player);
        grid->SetCellText(row, 2, lbl_8061977C->GetText(GetHandTextId(hand)), FEELEMENT_TEXT);
        float stamina = tables->ReadExtendedIntByKey(PITCHATTRIB_CURRENT_STAMINA_NL, player);
        float fullStamina = tables->ReadExtendedIntByKey(PITCHATTRIB_STAMINA, player);
        sprintf(string, "%d%%", (int)(stamina / fullStamina * 100.0f));
        grid->SetCellText(row, 3, string, FEELEMENT_TEXT_BUTTON);
    } else {
        USTR_strcpy(name, lbl_8061977C->GetText(14325));
        grid->SetCellText(row, 1, name, FEELEMENT_TEXT);
        grid->SetCellText(row, 2, " ", FEELEMENT_TEXT);
        grid->SetCellVisible(row, 3, false);
    }
}

// Drops the picks and fills both lists: the five starters, and the bullpen with three long
// relievers, four middle relievers, two setup men and the closer. The selected row stays selected.
void cFELineupPitching::UpdateLists() {
    cDatabaseTableManager* tables = lbl_8061930C;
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
    Get("YELLOWTEXT1", true)->AsGroup()->Get("BATS", true)->AsText()->SetTextId(3322);
    Get("YELLOWTEXT2", true)->AsGroup()->Get("BATS", true)->AsText()->SetTextId(3322);
    Get("YELLOWTEXT2", true)->AsGroup()->Get("POS", true)->AsText()->SetTextId(6728);
    Get("BENCH", true)->AsText()->SetTextId(9767);
    Get("YELLOWTEXT1", true)->AsGroup()->Get("AVG", true)->AsText()->SetTextId(16469);
    Get("YELLOWTEXT2", true)->AsGroup()->Get("AVG", true)->AsText()->SetTextId(16469);
    int i;
    mCell1->SetRowCount(5, false);
    mCell1->Init();
    for (i = 0; i < 5; ++i) {
        unsigned int player = tables->GetStarter(mTeam, i);
        ShowPitcher(tables, mCell1, player, mPlayers1, i, 3712);
    }
    mCell1->SetHighlighted(true);
    mCell2->SetRowCount(10, false);
    mCell2->Init();
    for (i = 0; i < 3; ++i) {
        unsigned int player =
            i < tables->CountLongRelievers(mTeam) ? tables->GetLongReliever(mTeam, i) : 0;
        ShowPitcher(tables, mCell2, player, mPlayers2, i, 3715);
    }
    for (i = 0; i < 4; ++i) {
        unsigned int player =
            i < tables->CountMiddleRelievers(mTeam) ? tables->GetMiddleReliever(mTeam, i) : 0;
        ShowPitcher(tables, mCell2, player, mPlayers2, i + 3, 3716);
    }
    for (i = 0; i < 2; ++i) {
        unsigned int player = i < tables->CountSetupMen(mTeam) ? tables->GetSetupMan(mTeam, i) : 0;
        ShowPitcher(tables, mCell2, player, mPlayers2, i + 7, 3717);
    }
    for (i = 0; i < 1; ++i) {
        unsigned int player = i < tables->CountClosers(mTeam) ? tables->GetCloser(mTeam, i) : 0;
        ShowPitcher(tables, mCell2, player, mPlayers2, i + 9, 3711);
    }
    mCell2->SetHighlighted(true);
    SetActiveGrid(mActiveGrid);
    if (selected >= 0 && selected < mActiveGrid->GetRowCount())
        mActiveGrid->SetRow(selected);
    ShowSelectedPlayer();
    if (mPlayerInfoBar->GetPlayer1())
        mPlayerInfoBar->SetPlayer1(mPlayers1[mCell1->GetRow()]);
    if (mPlayerInfoBar->GetPlayer2())
        mPlayerInfoBar->SetPlayer2(mPlayers2[mCell2->GetRow()]);
}

// Picks a starter, puts the pitcher back when it is the same one again, or changes the places of
// two starters. In a franchise the pitcher who starts next stays the next one.
void cFELineupPitching::PickFromList1(int row) {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int player = mPlayers1[row];
    if (mPick1 == -1) {
        if (mPick2 != -1 || player) {
            FrontendAudio::Get()->Play(163);
            if (mPick2 == -1) {
                mPick1 = row;
                mCell1->SetCellSelected(row, 1, true);
            } else {
                SwapPitchers(row, mPick2);
            }
        }
    } else {
        FrontendAudio::Get()->Play(163);
        if (row == mPick1) {
            mCell1->SetCellSelected(row, 1, false);
            mPick1 = -1;
        } else if (mPlayers1[row]) {
            mCell1->SetCellSelected(mPick1, 1, false);
            unsigned int nextStarter;
            if (cFESettings::Get()->IsFranchise() == true)
                nextStarter = tables->GetNextStarter(mTeam);
            else
                nextStarter = 0;
            tables->SetStarter(mTeam, mPlayers1[mPick1], row);
            tables->SetStarter(mTeam, mPlayers1[row], mPick1);
            if (nextStarter)
                tables->SetNextStarter(mTeam, nextStarter);
            mPick1 = -1;
            UpdateLists();
        }
    }
}

// Picks a pitcher of the bullpen, puts the pitcher back when it is the same one again, gives the
// pitcher an open place, or changes the roles of two pitchers. The closer cannot take an open
// place.
void cFELineupPitching::PickFromList2(int row) {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int player = mPlayers2[row];
    if (mPick2 == -1) {
        if (player) {
            FrontendAudio::Get()->Play(163);
            if (mPick1 == -1) {
                if (mPlayers2[row]) {
                    mPick2 = row;
                    mCell2->SetCellSelected(row, 1, true);
                }
            } else if (mPlayers2[row]) {
                SwapPitchers(mPick1, row);
            }
        }
    } else {
        FrontendAudio::Get()->Play(163);
        if (row == mPick2) {
            mCell2->SetCellSelected(mPick2, 1, false);
            mPick2 = -1;
        } else if (!mPlayers2[row]) {
            unsigned int picked = mPlayers2[mPick2];
            if (!tables->IsCloser(mTeam, picked)) {
                if (tables->IsLongReliever(mTeam, picked))
                    tables->RemoveLongReliever(mTeam, picked);
                else if (tables->IsMiddleReliever(mTeam, picked))
                    tables->RemoveMiddleReliever(mTeam, picked);
                else if (tables->IsSetupMan(mTeam, picked))
                    tables->RemoveSetupMan(mTeam, picked);
                if (row <= 2)
                    tables->AddLongReliever(mTeam, picked);
                else if (row <= 6)
                    tables->AddMiddleReliever(mTeam, picked);
                else if (row <= 8)
                    tables->AddSetupMan(mTeam, picked);
                else
                    tables->AddCloser(mTeam, picked);
                UpdateLists();
            }
        } else {
            unsigned int player1 = mPlayers2[row < mPick2 ? mPick2 : row];
            unsigned int player2 = mPlayers2[row > mPick2 ? mPick2 : row];
            int role1;
            if (tables->IsLongReliever(mTeam, player1))
                role1 = RELIEF_LONG;
            else if (tables->IsMiddleReliever(mTeam, player1))
                role1 = RELIEF_MIDDLE;
            else if (tables->IsSetupMan(mTeam, player1))
                role1 = RELIEF_SETUP;
            else
                role1 = RELIEF_CLOSER;
            int role2;
            if (tables->IsLongReliever(mTeam, player2))
                role2 = RELIEF_LONG;
            else if (tables->IsMiddleReliever(mTeam, player2))
                role2 = RELIEF_MIDDLE;
            else if (tables->IsSetupMan(mTeam, player2))
                role2 = RELIEF_SETUP;
            else
                role2 = RELIEF_CLOSER;
            int place;
            if (role1 == RELIEF_LONG) {
                tables->FindLongReliever(mTeam, player1, &place);
                tables->SetLongReliever(mTeam, place, player2);
            } else if (role1 == RELIEF_MIDDLE) {
                tables->FindMiddleReliever(mTeam, player1, &place);
                tables->SetMiddleReliever(mTeam, place, player2);
            } else if (role1 == RELIEF_SETUP) {
                tables->FindSetupMan(mTeam, player1, &place);
                tables->SetSetupMan(mTeam, place, player2);
            } else {
                tables->FindCloser(mTeam, player1, &place);
                tables->SetCloser(mTeam, place, player2);
            }
            if (role2 == RELIEF_LONG) {
                tables->FindLongReliever(mTeam, player2, &place);
                tables->SetLongReliever(mTeam, place, player1);
            } else if (role2 == RELIEF_MIDDLE) {
                tables->FindMiddleReliever(mTeam, player2, &place);
                tables->SetMiddleReliever(mTeam, place, player1);
            } else if (role2 == RELIEF_SETUP) {
                tables->FindSetupMan(mTeam, player2, &place);
                tables->SetSetupMan(mTeam, place, player1);
            } else {
                tables->FindCloser(mTeam, player2, &place);
                tables->SetCloser(mTeam, place, player1);
            }
            UpdateLists();
        }
    }
}

// Makes a pitcher of the bullpen a starter, and gives the starter at that place the role in the
// bullpen that this leaves open.
void cFELineupPitching::SwapPitchers(int row1, int row2) {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int starter = mPlayers1[row1];
    unsigned int reliever = mPlayers2[row2];
    if (tables->IsLongReliever(mTeam, reliever)) {
        tables->RemoveLongReliever(mTeam, reliever);
        if (starter)
            tables->AddLongReliever(mTeam, starter);
    } else if (tables->IsMiddleReliever(mTeam, reliever)) {
        tables->RemoveMiddleReliever(mTeam, reliever);
        if (starter)
            tables->AddMiddleReliever(mTeam, starter);
    } else if (tables->IsSetupMan(mTeam, reliever)) {
        tables->RemoveSetupMan(mTeam, reliever);
        if (starter)
            tables->AddSetupMan(mTeam, starter);
    } else if (tables->IsCloser(mTeam, reliever)) {
        tables->RemoveCloser(mTeam, reliever);
        if (starter)
            tables->AddCloser(mTeam, starter);
    } else {
        return;
    }
    if (row1 <= 4)
        tables->SetStarter(mTeam, mPlayers2[row2], row1);
    else
        tables->AddStarter(mTeam, mPlayers2[row2]);
    UpdateLists();
}

// Whether the player information bar is open for the list that is used now.
bool cFELineupPitching::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFELineupPitching::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Lets the open places of the rotation be selected, or not.
void cFELineupPitching::EnableEmptyRows1(bool enabled) {
    int count = mCell1->GetRowCount();
    for (int i = 0; i < count; ++i) {
        if (!mPlayers1[i])
            mCell1->SetRowEnabled(i, enabled);
    }
}

// Lets the open places of the bullpen be selected, or not.
void cFELineupPitching::EnableEmptyRows2(bool enabled) {
    for (int i = 0; i < mCell2->GetRowCount(); ++i) {
        if (!mPlayers2[i]) {
            for (int j = 0; j < mCell2->GetColumnCount(); ++j)
                mCell2->SetCellEnabled(i, j, enabled);
        }
    }
}

// Gives each healthy pitcher of a team who has no role an open one, the best pitchers first. Those
// whose first position is starter try the rotation before the bullpen, the others the bullpen
// first.
void cFELineupPitching::AssignPitchers(unsigned int team) {
    cDatabaseTableManager* tables = lbl_8061930C;
    cPlayerList<40> pitchers;
    ListRosterPitchers(&pitchers, team);
    SortByOverall(&pitchers, 1);
    for (unsigned int i = 0; i < pitchers.GetCount(); ++i) {
        unsigned int player = pitchers[i];
        if (!tables->IsPitcher(player))
            continue;
        bool isInjured = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player) != 0;
        if (isInjured || tables->IsStarter(team, player) || tables->IsLongReliever(team, player) ||
            tables->IsMiddleReliever(team, player) || tables->IsSetupMan(team, player) ||
            tables->IsCloser(team, player))
            continue;
        bool isAssigned = false;
        bool isStarter = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) ==
                         POSITION_PITCHER;
        for (int pass = 0; pass < 2; ++pass) {
            if ((pass == 0 && isStarter) || (pass == 1 && !isStarter)) {
                if (tables->CountStarters(team) < 5) {
                    tables->AddStarter(team, player);
                    isAssigned = true;
                }
            } else if (tables->CountClosers(team) < 1) {
                tables->AddCloser(team, player);
                isAssigned = true;
            } else if (tables->CountLongRelievers(team) < 3) {
                tables->AddLongReliever(team, player);
                isAssigned = true;
            } else if (tables->CountMiddleRelievers(team) < 4) {
                tables->AddMiddleReliever(team, player);
                isAssigned = true;
            } else if (tables->CountSetupMen(team) < 2) {
                tables->AddSetupMan(team, player);
                isAssigned = true;
            }
            if (isAssigned)
                break;
        }
    }
}

// Asks the user what to do when a team has fewer than five starters or no closer.
bool cFELineupPitching::CheckPitchers(unsigned int team) {
    cDatabaseTableManager* tables = lbl_8061930C;
    if (tables->CountStarters(team) > 4 && tables->CountClosers(team) > 0)
        return true;
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    unsigned short text[1000];
    FormatRosterProblem(team, ROSTER_NO_CLOSER, text);
    AppendText(text, lbl_8061977C->GetText(20288));
    mTeamToFix = team;
    popup->Set(this, OnPitchersAnswer, 0, text, 3, -1, 1, lbl_8061977C->GetText(17752),
               lbl_8061977C->GetText(19878), lbl_8061977C->GetText(20289), 0, 0, 0);
    popup->Open();
    return false;
}

// The user's answer: go back to the pitchers, have them chosen, or leave the screen as they are.
void cFELineupPitching::OnPitchersAnswer(int choice, cFEMenuScreen* owner) {
    cFELineupPitching* screen = (cFELineupPitching*)owner;
    if (!choice)
        return;
    if (choice == 1) {
        if (!lbl_8061930C->GetOrganization(screen->mTeamToFix)) {
            fn_8055F5A0(screen->mTeamToFix);
        } else {
            fn_80562E34(screen->mTeamToFix);
            unsigned int team = 0;
            int problem = 0;
            if (!cSeason::Get()->CheckUserRosters(&team, &problem))
                fn_8055EAFC(screen->mTeamToFix);
        }
        screen->UpdateLists();
        screen->ShowSelectedPlayer();
        screen->UpdateNavBar();
    } else if (choice == 2) {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, screen);
    }
}
