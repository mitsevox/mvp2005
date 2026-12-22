#include "common/frontend/screens/felineupbatting.h"

#include "common/frontend/fegridgroup.h"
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
    mUnk15C = 0;
    mUnk160 = 0;
    mUnk164 = 0;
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
    if (Unk8044C48C() == 1)
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mCell1) {
        PickFromList1(row);
    } else if (mActiveGrid == mCell2 && mActiveGrid->GetRowCount() > 0) {
        PickFromList2(row);
    }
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
