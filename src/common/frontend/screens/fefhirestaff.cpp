#include "common/frontend/screens/fefhirestaff.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

extern "C" void fn_8007C328(cDatabaseTableManager* manager, int staff, unsigned int team);

// Stops loading pictures.
void cFEFHireStaff::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Runs the command that was picked on the navigation bar, when the staff is that of the user's own
// team.
void cFEFHireStaff::OnNavBar(int command, int pad) {
    if (mTeamKey == lbl_8061930C->GetLabelRowWord(0) || !mUnk138) {
        switch (command) {
        case 0:
            GoToContract();
            break;
        case 1:
            GoBack();
            break;
        case 2:
            AskToSign();
            break;
        case 3:
            AskToRelease();
            break;
        case 4:
            AskToFinish();
            break;
        }
    }
}

// Moves up in the list that is in use.
bool cFEFHireStaff::OnUp(int pad) {
    mActiveGrid->OnUp();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFHireStaff::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use.
bool cFEFHireStaff::OnDown(int pad) {
    mActiveGrid->OnDown();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFHireStaff::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the people without a job.
bool cFEFHireStaff::OnLeft(int pad) {
    if (mActiveGrid != mUnsignedGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mUnsignedGrid);
    return false;
}

// Leaves the button alone.
bool cFEFHireStaff::OnLeftReleased(int pad) {
    return false;
}

// Goes over to the staff of the team.
bool cFEFHireStaff::OnRight(int pad) {
    if (mActiveGrid != mTeamGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mTeamGrid);
    return false;
}

// Leaves the button alone.
bool cFEFHireStaff::OnRightReleased(int pad) {
    return false;
}

// Turns the position back.
bool cFEFHireStaff::OnPrevious(int pad) {
    mPositionSpin->OnPrevious(true);
    return false;
}

// Stops turning the position back.
bool cFEFHireStaff::OnPreviousReleased(int pad) {
    mPositionSpin->OnPreviousReleased();
    return false;
}

// Turns the position on.
bool cFEFHireStaff::OnNext(int pad) {
    mPositionSpin->OnNext(true);
    return false;
}

// Stops turning the position on.
bool cFEFHireStaff::OnNextReleased(int pad) {
    mPositionSpin->OnNextReleased();
    return false;
}

// Another person was selected: shows the card.
void cFEFHireStaff::OnGridMove(cFEGridGroup* grid) {
    UpdateCard();
}

// Lets the person who has the chosen job go, when it is the user's own team, and brings the lists
// up to date.
void cFEFHireStaff::ReleaseStaff() {
    if (mTeamStaff && lbl_8061930C->GetLabelRowWord(0) == mTeamKey) {
        fn_8007C328(lbl_8061930C, mTeamStaff, lbl_8061930C->GetLabelRowWord(0));
        UpdateUnsigned();
        UpdateTeamStaff();
        UpdateCounts();
    }
}

// The list in use is lit only while the screen has the controller.
void cFEFHireStaff::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mActiveGrid->SetHighlighted(enabled);
}

// The job that the lists are for.
int cFEFHireStaff::GetPosition() {
    return mPositionList->GetIndex();
}

// Lights a list, makes it the one in use and shows the person who is selected there.
void cFEFHireStaff::SetActiveGrid(cFEGridGroup* grid) {
    mActiveGrid->SetHighlighted(false);
    mActiveGrid = grid;
    mActiveGrid->SetHighlighted(true);
    UpdateCard();
}

// Another job was chosen: shows who has it, who could be hired for it, and the card.
void cFEFHireStaff::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mPositionSpin) {
        UpdateTeamStaff();
        UpdateUnsigned();
        UpdateCard();
    }
}

// Brings the card, the ratings and the counts up to date.
void cFEFHireStaff::UpdateCard() {
    ShowRatings(GetPosition());
    UpdateCounts();
    ShowSelectedPerson();
}

// Offers to let the game fill the jobs, in the part of the franchise where that is allowed.
bool cFEFHireStaff::OnButton4(int pad) {
    if (mUnk138 && !mUnk134 && !mUnk13C) {
        OnNavBar(4, pad);
        return true;
    }
    return false;
}
