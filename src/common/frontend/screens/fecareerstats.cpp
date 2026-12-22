#include "common/frontend/screens/fecareerstats.h"

#include "common/frontend/fespingroup.h"

// Has nothing of its own to find in the layout.
void cFECareerStats::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to do each frame.
void cFECareerStats::Update() {
    cFEMenuScreen::Update();
}

// Nothing to do when a choice is turned.
void cFECareerStats::OnSpin(cFESpinGroup* spin, bool next) {}

// Takes the button and does nothing with it.
bool cFECareerStats::OnLeftReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFECareerStats::OnRightReleased(int pad) {
    return true;
}

// Stops turning back the order of the list and the columns in view.
bool cFECareerStats::OnPreviousReleased(int pad) {
    mSortSpin->OnPreviousReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Stops turning on the order of the list and the columns in view.
bool cFECareerStats::OnNextReleased(int pad) {
    mSortSpin->OnNextReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Stops turning the league back.
bool cFECareerStats::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return false;
}

// Stops turning the league on.
bool cFECareerStats::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    return false;
}
