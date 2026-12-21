#include "common/frontend/screens/feffarmteam.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fespingroup.h"

// Has nothing of its own to find in the layout.
void cFEFFarmTeam::Init() {
    cFEMenuScreen::Init();
}

// Goes on to the next screen.
bool cFEFFarmTeam::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the button alone.
bool cFEFFarmTeam::OnLeftReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFFarmTeam::OnRightReleased(int pad) {
    return false;
}

// Moves up in the inactive list.
bool cFEFFarmTeam::OnUp(int pad) {
    mInactiveGrid->OnUp();
    return true;
}

// Up was let go: the inactive list stops scrolling.
bool cFEFFarmTeam::OnUpReleased(int pad) {
    mInactiveGrid->OnUpReleased();
    return true;
}

// Moves down in the inactive list.
bool cFEFFarmTeam::OnDown(int pad) {
    mInactiveGrid->OnDown();
    return true;
}

// Down was let go: the inactive list stops scrolling.
bool cFEFFarmTeam::OnDownReleased(int pad) {
    mInactiveGrid->OnDownReleased();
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

// The selection in the inactive list is lit only while the screen has the controller.
void cFEFFarmTeam::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mInactiveGrid->SetHighlighted(enabled);
}
