#include "common/frontend/screens/fesearchtbs.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"
#include "common/audio/audio.h"

// Runs the command that was picked on the navigation bar.
void cFESearchTbs::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        GoToTrade();
        break;
    case 2:
        SortByColumn();
        break;
    case 3:
        ShowPlayerInfo();
        break;
    case 4:
        HidePlayerInfo();
        break;
    }
}

// Another player was selected: shows that player and what can be done.
void cFESearchTbs::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        Unk804AB774();
        UpdateNavBar();
    }
}

// Moves up in the list of players.
bool cFESearchTbs::OnUp(int pad) {
    mCell->OnUp();
    return false;
}

// Up was let go: the list of players stops scrolling.
bool cFESearchTbs::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return false;
}

// Moves down in the list of players.
bool cFESearchTbs::OnDown(int pad) {
    mCell->OnDown();
    return false;
}

// Down was let go: the list of players stops scrolling.
bool cFESearchTbs::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return false;
}

// Moves left in the list of players.
bool cFESearchTbs::OnLeft(int pad) {
    mCell->OnLeft();
    return false;
}

// Left was let go: the list of players stops scrolling.
bool cFESearchTbs::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return false;
}

// Moves right in the list of players.
bool cFESearchTbs::OnRight(int pad) {
    mCell->OnRight();
    return false;
}

// Right was let go: the list of players stops scrolling.
bool cFESearchTbs::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return false;
}

// Turns the choice back.
bool cFESearchTbs::OnPrevious(int pad) {
    mSpin->OnPrevious(true);
    return true;
}

// Stops turning the choice back.
bool cFESearchTbs::OnPreviousReleased(int pad) {
    mSpin->OnPreviousReleased();
    return true;
}

// Turns the choice on.
bool cFESearchTbs::OnNext(int pad) {
    mSpin->OnNext(true);
    return true;
}

// Stops turning the choice on.
bool cFESearchTbs::OnNextReleased(int pad) {
    mSpin->OnNextReleased();
    return true;
}

// Leaves the screen.
void cFESearchTbs::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Closes the player information bar and frees the spinner again.
void cFESearchTbs::HidePlayerInfo() {
    FrontendAudio::Get()->Play(157);
    mPlayerInfoBar->SetPlayer2(0);
    UpdateNavBar();
    mSpin->SetEnabled(true);
}

// Offers what can be done with a player of the list, if the search found any.
void cFESearchTbs::UpdateNavBar() {
    if (mUnk150) {
        mNavBar->Add(0, 16, 1);
        if (!mPlayerInfoBar->GetPlayer2()) {
            mNavBar->Add(3, 6703, 3);
            mNavBar->Add(2, 8218, 2);
        } else {
            mNavBar->Add(3, 14242, 4);
            mNavBar->Remove(2);
        }
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
        mNavBar->Remove(2);
    }
}
