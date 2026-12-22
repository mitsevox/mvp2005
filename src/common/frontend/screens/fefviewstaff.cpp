#include "common/frontend/screens/fefviewstaff.h"

#include "common/frontend/fegridgroup.h"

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
