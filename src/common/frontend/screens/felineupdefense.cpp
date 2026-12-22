#include "common/frontend/screens/felineupdefense.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

// Starts with nothing looked up or chosen.
cFELineupDefense::cFELineupDefense(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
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
    mUnk23C = 0;
    mUnk240 = 1;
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

// Goes on to the next of the team's line-ups.
bool cFELineupDefense::OnButton2(int pad) {
    if (!mUnk23C || IsPlayerInfoShown() == 1)
        return false;
    FrontendAudio::Get()->Play(163);
    mLineupList->Next();
    SetLineup(mLineupList->GetIndex());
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
    Unk80453D84(mTeamLogo->GetTeam());
}

// Another team or league was chosen: shows that team and its selected player.
void cFELineupDefense::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        Unk80453D84(mTeamName->GetTeam());
    } else if (spin == mLeagueSpin) {
        int league = mLeagueList->GetIndex();
        mTeamLogo->SetLeague(league, true);
        mTeamName->SetLeague(league, true);
        Unk80453D84(mTeamLogo->GetTeam());
    }
    ShowSelectedPlayer();
}

// Shows the given team and its selected player.
void cFELineupDefense::Unk230(int value, int team) {
    Unk80453D84(team);
    ShowSelectedPlayer();
}

// A pick with the pointer: goes over to the list it is in, and picks the player there when that
// does not clash with the player who is picked already.
bool cFELineupDefense::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell1) {
        if ((mPick1 == -1 && mPick2 == -1) || mPick1 == column)
            PickFromList1(column);
        SetActiveGrid(mCell1);
    } else if (element == mCell2) {
        if (mPick1 == -1)
            PickFromList2(column);
        SetActiveGrid(mCell2);
    }
    ShowSelectedPlayer();
    return false;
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
    Unk8045373C();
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

// Whether the player information bar is open for the list that is used now.
bool cFELineupDefense::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
int cFELineupDefense::IsPlayerInfoShown() {
    int isShown = 0;
    if (mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2())
        isShown = 1;
    return isShown;
}
