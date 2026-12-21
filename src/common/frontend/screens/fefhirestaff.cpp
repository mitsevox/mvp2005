#include "common/frontend/screens/fefhirestaff.h"

#include "common/frontend/fespingroup.h"

// Leaves the button alone.
bool cFEFHireStaff::OnLeftReleased(int pad) {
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
