#include "common/frontend/screens/felineuppinchrunner.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "unk/audio.h"

// Fills the panel with a player's skills at bat or on the mound.
extern "C" void fn_80122D40(cFEGroup* panel, unsigned int player, int nameForm, int unk6, int unk7,
                            int unk8);

// Starts with nothing looked up or chosen.
cFELineupPinchRunner::cFELineupPinchRunner(const char* name, bool visible, bool enabled, int x,
                                           int y, int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mCell1 = 0;
    mCell2 = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mNavBar = 0;
    mPlayerInfoBar = 0;
    mBatPitchInfo = 0;
    mActiveGrid = 0;
    mPick1 = -1;
    mPick2 = -1;
    mUnk230 = 0;
}

// Keeps both lists on the column of the names and the player information bar on the selected
// player.
void cFELineupPinchRunner::Update() {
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
            if (mPlayerInfoBar->GetPlayer1() != mUnk168[mActiveGrid->GetRow()])
                mPlayerInfoBar->SetPlayer1(mUnk168[mActiveGrid->GetRow()]);
        } else if (mActiveGrid == mCell2 &&
                   mPlayerInfoBar->GetPlayer2() != mUnk1CC[mActiveGrid->GetRow()]) {
            mPlayerInfoBar->SetPlayer2(mUnk1CC[mActiveGrid->GetRow()]);
        }
    }
    Unk80480380();
}

// Picks the selected player from the list in use.
bool cFELineupPinchRunner::OnAccept(int pad) {
    if (IsPlayerInfoShown() || mUnk230)
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mCell1) {
        PickFromList1(row);
    } else if (mActiveGrid == mCell2) {
        PickFromList2(row);
    }
    return true;
}

// Goes on to the next screen.
bool cFELineupPinchRunner::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves up in the list that is in use and shows the player there.
bool cFELineupPinchRunner::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFELineupPinchRunner::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFELineupPinchRunner::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFELineupPinchRunner::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the first list.
bool cFELineupPinchRunner::OnLeft(int pad) {
    if (mActiveGrid != mCell1)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mCell1);
    ShowSelectedPlayer();
    return false;
}

// Goes over to the second list, unless the screen keeps to the first.
bool cFELineupPinchRunner::OnRight(int pad) {
    if (!mUnk230) {
        if (mActiveGrid != mCell2)
            FrontendAudio::Get()->Play(156);
        SetActiveGrid(mCell2);
        ShowSelectedPlayer();
    }
    return false;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPrevious(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPreviousReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNext(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNextReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPrevious2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPrevious2Released(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNext2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNext2Released(int pad) {
    return true;
}

// Shows how the selected player bats and pitches, with the logo of the team.
void cFELineupPinchRunner::ShowSelectedPlayer() {
    int player = 0;
    if (mActiveGrid == mCell1) {
        player = mUnk168[mActiveGrid->GetRow()];
        fn_80122D40(mBatPitchInfo, player, 1, 1, 0, 0);
    } else if (mActiveGrid == mCell2) {
        player = mUnk1CC[mActiveGrid->GetRow()];
        fn_80122D40(mBatPitchInfo, player, 1, 1, 0, 0);
    }
    if (player)
        mBatPitchInfo->Get("TEAMLOGO", true)->AsShapeList()->SelectValue(mUnk134);
}

// The pointer picks a player.
bool cFELineupPinchRunner::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell1) {
        if ((mPick1 == -1 && mPick2 == -1) || mPick1 == column || mPick1 != -1)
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

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFELineupPinchRunner::SetActiveGrid(cFEGridGroup* grid) {
    mCell1->SetHighlighted(false);
    mCell2->SetHighlighted(false);
    mActiveGrid = grid;
    grid->SetHighlighted(true);
    if (grid == mCell1) {
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mCell2) {
        mPlayerInfoBar->SelectSide(1, false);
    }
    Unk80480380();
}

// Picks a player of the first list to be swapped. With somebody of the second list picked already,
// the two change places. Picking the same player again puts the player back.
void cFELineupPinchRunner::PickFromList1(int row) {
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
void cFELineupPinchRunner::PickFromList2(int row) {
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

// Whether the player information bar is open for the list that is used now.
bool cFELineupPinchRunner::IsActivePlayerShown() {
    if (mActiveGrid == mCell1 && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mCell2 && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
int cFELineupPinchRunner::IsPlayerInfoShown() {
    int isShown = 0;
    if (mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2())
        isShown = 1;
    return isShown;
}
