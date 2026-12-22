#include "common/frontend/screens/fefviewstaff.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fepictureloader.h"

// Starts with nothing looked up or chosen.
cFEFViewStaff::cFEFViewStaff(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mCell = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mPayroll = 0;
    mBank = 0;
    mPitching = 0;
    mHitting = 0;
    mManager = 0;
    mScout = 0;
    mTrainer = 0;
    mStaff = 0;
    mName = 0;
    mPosition = 0;
    mStaffContract = 0;
    mBlackBar = 0;
    mUnk174 = 0;
    for (eStaffPosition position = STAFF_MANAGER; position < STAFF_POSITION_COUNT; ++position)
        mStaffIds[position] = 0;
}

// Has nothing of its own to do each frame.
void cFEFViewStaff::Update() {
    cFEMenuScreen::Update();
}

// Stops loading pictures.
void cFEFViewStaff::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}

// Runs the command that was picked on the navigation bar.
void cFEFViewStaff::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        GoToContract();
        break;
    case 2:
        GoToOrganization();
        break;
    }
}

// Moves up in the list of staff.
bool cFEFViewStaff::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of staff stops scrolling.
bool cFEFViewStaff::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of staff.
bool cFEFViewStaff::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of staff stops scrolling.
bool cFEFViewStaff::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Leaves the button alone.
bool cFEFViewStaff::OnPrevious(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFViewStaff::OnPreviousReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFViewStaff::OnNext(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFViewStaff::OnNextReleased(int pad) {
    return false;
}

// A pick with the pointer shows the person there.
bool cFEFViewStaff::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell)
        OnPicked(element);
    return false;
}

// Follows what the navigation bar should offer.
void cFEFViewStaff::Unk240() {
    UpdateNavBar();
}

// Leaves the name alone: the layout decides.
void cFEFViewStaff::GetNextScreen(char* name) {}

// The selection in the list of staff is lit only while the screen has the controller.
void cFEFViewStaff::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// The job of the staff member who is selected in the list.
eStaffPosition cFEFViewStaff::GetSelectedPosition() {
    switch (mCell->GetRow()) {
    case 0:
        return STAFF_MANAGER;
    case 1:
        return STAFF_MANAGER_2;
    case 2:
        return STAFF_HITTING_COACH;
    case 3:
        return STAFF_HITTING_COACH_2;
    case 4:
        return STAFF_PITCHING_COACH;
    case 5:
        return STAFF_PITCHING_COACH_2;
    case 6:
        return STAFF_SCOUT;
    case 7:
        return STAFF_SCOUT_2;
    case 8:
        return STAFF_SCOUT_3;
    case 9:
        return STAFF_TRAINER;
    }
    return STAFF_TRAINER;
}

// Another team was chosen: lists its staff and shows the selected person.
void cFEFViewStaff::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mStaff) {
        UpdateList();
        ShowSelectedPerson();
    }
}

// Shows the person who was picked.
void cFEFViewStaff::OnPicked(cFEElement* element) {
    ShowSelectedPerson();
}
