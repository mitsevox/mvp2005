#include "common/frontend/screens/feffarmteam.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "unk/audio.h"

// Has nothing of its own to find in the layout.
void cFEFFarmTeam::Init() {
    cFEMenuScreen::Init();
}

// Another team was chosen: shows its lists.
void cFEFFarmTeam::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        mUnk2C8 = 0;
        mTeam = cFESettings::GetTeamKey(mTeamLogos->GetIndex());
        UpdateLists();
    }
}

// Keeps the selection on the second column, and has the navigation bar follow it.
void cFEFFarmTeam::Unk240() {
    if (mSelectedGrid->GetRowCount() > 0 && mSelectedGrid->GetColumn() != 1)
        mSelectedGrid->SetColumn(1);
    UpdateNavBar();
}

// Goes on to the next screen.
bool cFEFFarmTeam::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves the selected player to the other list, unless the player information bar is up.
bool cFEFFarmTeam::OnAccept(int pad) {
    if (!IsPlayerInfoShown()) {
        MoveSelectedPlayer();
        return true;
    }
    return false;
}

// Goes over to the inactive list.
bool cFEFFarmTeam::OnLeft(int pad) {
    if (mSelectedGrid != mInactiveGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mInactiveGrid);
    return false;
}

// Leaves the button alone.
bool cFEFFarmTeam::OnLeftReleased(int pad) {
    return false;
}

// Goes over to the active list.
bool cFEFFarmTeam::OnRight(int pad) {
    if (mSelectedGrid != mActiveGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mActiveGrid);
    return false;
}

// Leaves the button alone.
bool cFEFFarmTeam::OnRightReleased(int pad) {
    return false;
}

// Moves up in the list that is in use.
bool cFEFFarmTeam::OnUp(int pad) {
    mSelectedGrid->OnUp();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFFarmTeam::OnUpReleased(int pad) {
    mSelectedGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use.
bool cFEFFarmTeam::OnDown(int pad) {
    mSelectedGrid->OnDown();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFFarmTeam::OnDownReleased(int pad) {
    mSelectedGrid->OnDownReleased();
    return true;
}

// Turns back the team, when there is more than one.
bool cFEFFarmTeam::OnPrevious(int pad) {
    if (mUnk154)
        mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning back the team.
bool cFEFFarmTeam::OnPreviousReleased(int pad) {
    if (mUnk154)
        mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns on the team, when there is more than one.
bool cFEFFarmTeam::OnNext(int pad) {
    if (mUnk154)
        mTeamSpin->OnNext(true);
    return true;
}

// Stops turning on the team.
bool cFEFFarmTeam::OnNextReleased(int pad) {
    if (mUnk154)
        mTeamSpin->OnNextReleased();
    return true;
}

// Always 0.
int cFEFFarmTeam::Unk804637F4() {
    return 0;
}

// The message was closed: the selection is lit again.
void cFEFFarmTeam::OnMessageClosed(int choice, cFEMenuScreen* owner) {
    cFEFFarmTeam* screen = (cFEFFarmTeam*)owner;
    screen->mSelectedGrid->SetHighlighted(true);
}

// Whether the player information bar is open for one of the two lists.
int cFEFFarmTeam::IsPlayerInfoShown() {
    int isShown = 0;
    if (mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2())
        isShown = 1;
    return isShown;
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFEFFarmTeam::SetActiveGrid(cFEGridGroup* grid) {
    mSelectedGrid->SetHighlighted(false);
    if (grid == mInactiveGrid) {
        mSelectedGrid = grid;
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mActiveGrid) {
        mSelectedGrid = grid;
        mPlayerInfoBar->SelectSide(1, false);
    }
    mSelectedGrid->SetHighlighted(true);
    UpdateNavBar();
}

// The selection in the list that is in use is lit only while the screen has the controller.
void cFEFFarmTeam::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mSelectedGrid->SetHighlighted(enabled);
}
