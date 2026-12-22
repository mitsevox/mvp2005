#include "common/frontend/screens/fefstaffcontract.h"

#include "common/frontend/fegridgroup.h"

// Has no state of its own.
cFEFStaffContract::cFEFStaffContract(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Moves up in the list of terms.
bool cFEFStaffContract::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of terms.
bool cFEFStaffContract::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of terms.
bool cFEFStaffContract::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of terms.
bool cFEFStaffContract::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of terms stops scrolling.
bool cFEFStaffContract::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// The selection in the list of terms is lit only while the screen has the controller.
void cFEFStaffContract::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}
