#include "common/frontend/screens/fefdraftplayer.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fespingroup.h"

// Moves up in the list that is in use.
bool cFEFDraftPlayer::OnUp(int pad) {
    mActiveGrid->OnUp();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFDraftPlayer::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use.
bool cFEFDraftPlayer::OnDown(int pad) {
    mActiveGrid->OnDown();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFDraftPlayer::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Leaves the button alone.
bool cFEFDraftPlayer::OnLeftReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFDraftPlayer::OnRightReleased(int pad) {
    return false;
}

// Turns the team back while the list of a team is in use and the team can change, else the
// position.
bool cFEFDraftPlayer::OnPrevious(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnPrevious(true);
    else
        mTeamSpin->OnPrevious(true);
    return false;
}

// Stops what OnPrevious turned.
bool cFEFDraftPlayer::OnPreviousReleased(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnPreviousReleased();
    else
        mTeamSpin->OnPreviousReleased();
    return false;
}

// Turns the team on while the list of a team is in use and the team can change, else the position.
bool cFEFDraftPlayer::OnNext(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnNext(true);
    else
        mTeamSpin->OnNext(true);
    return false;
}

// Stops what OnNext turned.
bool cFEFDraftPlayer::OnNextReleased(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnNextReleased();
    else
        mTeamSpin->OnNextReleased();
    return false;
}

// Turns back the league, when there is one to choose.
bool cFEFDraftPlayer::OnPrevious2(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnPrevious(true);
        return true;
    }
    return false;
}

// Stops turning back the league.
bool cFEFDraftPlayer::OnPrevious2Released(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnPreviousReleased();
        return true;
    }
    return false;
}

// Turns on the league, when there is one to choose.
bool cFEFDraftPlayer::OnNext2(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnNext(true);
        return true;
    }
    return false;
}

// Stops turning on the league.
bool cFEFDraftPlayer::OnNext2Released(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnNextReleased();
        return true;
    }
    return false;
}

// The selection in the list that is in use is lit only while the screen has the controller.
void cFEFDraftPlayer::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mActiveGrid->SetHighlighted(enabled);
}

// Does what the back button of the navigation bar does.
bool cFEFDraftPlayer::OnBack(int pad) {
    if (mUnk134 == 1) {
        OnNavBar(1, pad);
        return true;
    }
    return false;
}

// Does what command 7 of the navigation bar does.
bool cFEFDraftPlayer::OnButton4(int pad) {
    if (mUnk134 == 1) {
        OnNavBar(7, pad);
        return true;
    }
    return false;
}
