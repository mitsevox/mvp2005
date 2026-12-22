#include "common/frontend/screens/fefhirestaff.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

// The kind of work that belongs to a position of the staff.
extern "C" int fn_8008FD78(int position);

// The field of an organization that holds the person in a position of the staff.
extern "C" int fn_8008FE14(int position);

// Undoes the choice of a mode when the screens of a new season are left.
extern "C" void fn_800E4B70(void);

extern "C" void fn_8007C328(cDatabaseTableManager* manager, int staff, unsigned int team);

// Stops loading pictures.
void cFEFHireStaff::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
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

// The pointer changes between the two lists. It can also press the button that finishes the hiring.
bool cFEFHireStaff::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mUnsignedGrid) {
        SetActiveGrid(mUnsignedGrid);
    } else if (element == mTeamGrid) {
        SetActiveGrid(mTeamGrid);
    } else if (element == Get("AUTOFINISH", true)->AsGridGroup()) {
        OnNavBar(4, -1);
    }
    return false;
}

// Another person was selected: shows the card.
void cFEFHireStaff::OnGridMove(cFEGridGroup* grid) {
    UpdateCard();
}

// The answer to the question whether to hire the person: while the first staff is hired the next
// position follows.
void cFEFHireStaff::OnHireAnswer(int choice, cFEMenuScreen* owner) {
    cFEFHireStaff* screen = (cFEFHireStaff*)owner;
    if (choice) {
        screen->Unk804C60F4(screen->Unk804C60A4());
        if (screen->mUnk138)
            screen->Unk804C6F08();
    }
}

// The answer to AskToFinish: with yes the computer hires for the positions that are left.
void cFEFHireStaff::OnAutoFinishAnswer(int choice, cFEMenuScreen* owner) {
    cFEFHireStaff* screen = (cFEFHireStaff*)owner;
    if (choice) {
        screen->mUnk134 = 1;
        screen->SetEnabled(false);
        screen->mNavBar->SetEnabled(false);
        screen->mNavBar->SetVisible(false);
        screen->Get("STAFFINFOGRP", true)->SetVisible(false);
    }
}

// The answer to the question whether to leave although positions are open.
void cFEFHireStaff::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice) {
        fn_800E4B70();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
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

// Shows who holds the chosen position in the team.
void cFEFHireStaff::UpdateTeamStaff() {
    int field = fn_8008FE14(GetPosition());
    int role = fn_8008FD78(GetPosition());
    int staff = lbl_8061930C->ReadPayloadReferenceByKey(field, mTeamKey);
    mTeamStaff = staff;
    Unk804C6D00(mTeamGrid, 0, staff, role);
    mTeamGrid->SetHighlighted(true);
    if (mActiveGrid != mTeamGrid)
        mTeamGrid->SetHighlighted(false);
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

// Asks whether to let the computer hire for the positions that are left.
void cFEFHireStaff::AskToFinish() {
    mPopup->Set(this, OnAutoFinishAnswer, MayNotLeave, 23806, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Shows the staff of the given organization's first team.
void cFEFHireStaff::ShowOrganization(int organization) {
    ShowTeam(lbl_8061930C->ReadPayloadIntByKey(0, organization));
}

// Shows the logo, the name and the staff of the given team.
void cFEFHireStaff::ShowTeam(int team) {
    mTeamLogo->SelectTeam(team, false);
    mTopBar->Unk804A77AC(team);
    UpdateTeamStaff();
}

// Brings the card, the ratings and the counts up to date.
void cFEFHireStaff::UpdateCard() {
    ShowRatings(GetPosition());
    UpdateCounts();
    ShowSelectedPerson();
}

// Lists the ten positions. The screen starts at the one it was opened for, or at the first when the
// whole staff is hired.
void cFEFHireStaff::FillPositions() {
    mPositionList->Clear();
    mPositionList->Add(23200, 0);
    mPositionList->Add(23201, 0);
    mPositionList->Add(23202, 0);
    mPositionList->Add(23203, 0);
    mPositionList->Add(23204, 0);
    mPositionList->Add(23205, 0);
    mPositionList->Add(23206, 0);
    mPositionList->Add(23207, 0);
    mPositionList->Add(23208, 0);
    mPositionList->Add(23209, 0);
    if (!mUnk138)
        mPositionList->SetIndex(cFESettings::Get()->mData.mUnk030);
    else
        mPositionList->SetIndex(0);
}

// Offers to let the game fill the jobs, in the part of the franchise where that is allowed.
bool cFEFHireStaff::OnButton4(int pad) {
    if (mUnk138 && !mUnk134 && !mUnk13C) {
        OnNavBar(4, pad);
        return true;
    }
    return false;
}
