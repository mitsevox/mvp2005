#include "common/frontend/screens/feuserprofselect.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fesettings.h"

// Fills the panel with the details of a profile.
extern "C" void fn_800E26B4(int profile, cFEGroup* panel);

// Starts with nothing looked up or chosen.
cFEUserProfSelect::cFEUserProfSelect(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mProfiles = 0;
    mInfo = 0;
    mUnk13C = 0;
}

// Finds the lists. What the screen is for depends on where it was opened from.
void cFEUserProfSelect::Init() {
    cFEMenuScreen::Init();
    mProfiles = Get("PROFILES", true)->AsGridGroup();
    mProfiles->SetHighlightsRow(true);
    mInfo = Get("INFO", true)->AsGroup();
    if (cFESettings::Get()->mStamp == FE_STAMP_EDIT) {
        mUnk13C = 1;
    } else if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT) {
        mUnk13C = 2;
    }
}

// The profile in the selected row, or -1 for a new one: where a profile can be made, that is the
// first row.
int cFEUserProfSelect::GetSelectedProfile() {
    if (!mUnk13C)
        return mProfiles->GetRow() - 1;
    return mProfiles->GetRow();
}

// Shows the profile that is now selected.
void cFEUserProfSelect::OnGridMove(cFEGridGroup* grid) {
    if (grid == mProfiles)
        fn_800E26B4(GetSelectedProfile(), mInfo);
}

// Moves up in the list of profiles.
bool cFEUserProfSelect::OnUp(int pad) {
    mProfiles->OnUp();
    return true;
}

// Up was let go: the list of profiles stops scrolling.
bool cFEUserProfSelect::OnUpReleased(int pad) {
    mProfiles->OnUpReleased();
    return true;
}

// Moves down in the list of profiles.
bool cFEUserProfSelect::OnDown(int pad) {
    mProfiles->OnDown();
    return true;
}

// Down was let go: the list of profiles stops scrolling.
bool cFEUserProfSelect::OnDownReleased(int pad) {
    mProfiles->OnDownReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfSelect::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}
