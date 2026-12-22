#include "common/frontend/screens/felineuppitching.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

// Starts with nothing looked up or chosen.
cFELineupPitching::cFELineupPitching(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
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
    mUnk240 = 0;
    mCanChangeTeam = true;
    mUnk248 = 1;
    mUnk24C = 0;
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
    Unk804834AC(mTeamLogo->GetTeam());
}

// Another team or league was chosen: shows that team and its selected player.
void cFELineupPitching::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        Unk804834AC(mTeamName->GetTeam());
    } else if (spin == mLeagueSpin) {
        int league = mLeagueList->GetIndex();
        mTeamLogo->SetLeague(league, true);
        mTeamName->SetLeague(league, true);
        Unk804834AC(mTeamLogo->GetTeam());
    }
    ShowSelectedPlayer();
}

// Shows the given team and its selected player.
void cFELineupPitching::Unk230(int value, int team) {
    Unk804834AC(team);
    ShowSelectedPlayer();
}

// A pick with the pointer: goes over to the list it is in, and picks the player there when that
// does not clash with the player who is picked already.
bool cFELineupPitching::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell1) {
        if ((mPick1 == -1 && mPick2 == -1) || mPick1 == column)
            PickFromList1(column);
        SetActiveGrid(mCell1);
    } else if (element == mCell2) {
        if (mPick1 == -1 && (mPick2 == -1 || mPick2 == column))
            PickFromList2(column);
        SetActiveGrid(mCell2);
    }
    ShowSelectedPlayer();
    return false;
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

// Whether the player information bar is open for the list that is used now.
bool cFELineupPitching::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
int cFELineupPitching::IsPlayerInfoShown() {
    int isShown = 0;
    if (mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2())
        isShown = 1;
    return isShown;
}
