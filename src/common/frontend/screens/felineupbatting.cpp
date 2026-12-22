#include "common/frontend/screens/felineupbatting.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

// Starts with nothing looked up or chosen.
cFELineupBatting::cFELineupBatting(const char* name, bool visible, bool enabled, int x, int y,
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
    mUnk174 = 0;
    mUnk240 = 0;
    mUnk244 = 0;
    mUnk248 = 1;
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

// Goes on to the next of the team's batting orders.
bool cFELineupBatting::OnButton2(int pad) {
    if (!mUnk240 || IsPlayerInfoShown() == 1)
        return false;
    FrontendAudio::Get()->Play(163);
    mLineupList->Next();
    SetLineup(mLineupList->GetIndex());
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
    Unk8044B454(mTeamLogo->GetTeam());
}

// Another team or league was chosen: shows that team and its selected player.
void cFELineupBatting::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        Unk8044B454(mTeamName->GetTeam());
    } else if (spin == mLeagueSpin) {
        int league = mLeagueList->GetIndex();
        mTeamLogo->SetLeague(league, true);
        mTeamName->SetLeague(league, true);
        Unk8044B454(mTeamLogo->GetTeam());
    }
    ShowSelectedPlayer();
}

// Shows the given team and its selected player.
void cFELineupBatting::Unk230(int value, int team) {
    Unk8044B454(team);
    ShowSelectedPlayer();
}

// A pick with the pointer: goes over to the list it is in, and picks the player there when that
// does not clash with the player who is picked already.
bool cFELineupBatting::OnPointer(cFEElement* element, int row, int column, int value) {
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
    Unk8044ADA4();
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
            int count = lbl_8061930C->GetIndexedRowSectionMappingCapacity(mUnk134, mLineup);
            for (int i = 0; i < count; i++) {
                if (!lbl_8061930C->GetIndexedRowSectionMapping(mUnk134, mLineup, i)) {
                    mCell1->SetRowEnabled(i, false);
                    SetActiveGrid(mCell2);
                    mUnk174 = i;
                }
            }
        } else {
            Unk8044C314(mPick1, row);
        }
    } else if (row == mPick2) {
        mCell2->SetCellSelected(row, 1, false);
        mPick2 = -1;
        mCell1->SetRowEnabled(mUnk174, true);
        mCell1->SetRow(mUnk174);
        SetActiveGrid(mCell2);
    } else {
        mCell2->SetCellSelected(mPick2, 1, false);
        mPick2 = row;
        mCell2->SetCellSelected(row, 1, true);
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
int cFELineupBatting::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}
