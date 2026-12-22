#include "common/frontend/screens/feuserprofiles.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "unk/audio.h"

// Fills the panel with the details of a profile.
extern "C" void fn_800E26B4(int profile, cFEGroup* panel);

// Starts with nothing looked up or chosen.
cFEUserProfiles::cFEUserProfiles(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mActions = 0;
    mSlot = -1;
    mCell = 0;
    mReplace = 0;
}

// Has nothing of its own to give back.
cFEUserProfiles::~cFEUserProfiles() {}

// Offers the buttons of the screen and shows the profile that is in use: its details, its team's
// colours and whether it still has to be saved.
void cFEUserProfiles::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(1);
    navBar->Add(0, 16, 0);
    int profile = lbl_8061930C->GetSelectedStoredRow();
    fn_800E26B4(profile, Get("INFO", true)->AsGroup());
    mActions->SetSelection(0, 0);
    mActions->SetHighlighted(true);
    if (profile != -1) {
        unsigned int team = lbl_8061930C->GetRowWord(profile, 0);
        mGradient = Get("TEAMGRADS", true)->AsGroup()->Get("GRADIENT", true)->AsShapeList();
        mGradient->SelectTeam(team, false);
        Get("TEAMGRADS", true)->SetVisible(true);
    } else {
        Get("TEAMGRADS", true)->SetVisible(false);
    }
    if (lbl_8061930C->GetSelectedStoredRow() != -1 && lbl_8061930C->IsStoredRowDirty(profile)) {
        Get("PROFDIRTYTEXT", true)->SetVisible(true);
        Get("PROFDIRTY", true)->SetVisible(true);
    } else {
        Get("PROFDIRTYTEXT", true)->SetVisible(false);
        Get("PROFDIRTY", true)->SetVisible(false);
    }
}

// Has nothing of its own to do each frame.
void cFEUserProfiles::Update() {
    cFEMenuScreen::Update();
}

// Picks the place for a new profile, or runs the selected command. The last row of the list gives
// up.
bool cFEUserProfiles::OnAccept(int pad) {
    if (mCell->mEnabled) {
        if (mCell->GetRow() == mCell->GetRowCount() - 1)
            CloseReplace(false);
        else
            CloseReplace(true);
    } else {
        OnNavBar(0, 0);
    }
    return true;
}

// Moves up in the list of profiles while that is open, else in the menu.
bool cFEUserProfiles::OnUp(int pad) {
    if (mCell->mEnabled)
        mCell->OnUp();
    else
        mActions->OnUp();
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFEUserProfiles::OnUpReleased(int pad) {
    if (mCell->mEnabled)
        mCell->OnUpReleased();
    else
        mActions->OnUpReleased();
    return true;
}

// Moves down in the list of profiles while that is open, else in the menu.
bool cFEUserProfiles::OnDown(int pad) {
    if (mCell->mEnabled)
        mCell->OnDown();
    else
        mActions->OnDown();
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFEUserProfiles::OnDownReleased(int pad) {
    if (mCell->mEnabled)
        mCell->OnDownReleased();
    else
        mActions->OnDownReleased();
    return true;
}

// Moves left in the menu.
bool cFEUserProfiles::OnLeft(int pad) {
    mActions->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEUserProfiles::OnLeftReleased(int pad) {
    mActions->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEUserProfiles::OnRight(int pad) {
    mActions->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEUserProfiles::OnRightReleased(int pad) {
    mActions->OnRightReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfiles::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}

// Puts away the list of profiles to replace and goes on with the one that was picked, if any.
void cFEUserProfiles::CloseReplace(bool picked) {
    mReplace->SetEnabled(false);
    mReplace->SetVisible(false);
    mActions->SetEnabled(true);
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->SetEnabled(true);
    if (picked) {
        mSlot = mCell->GetRow();
        OnNavBar(0, 0);
    } else {
        FrontendAudio::Get()->Play(157);
        mSlot = -1;
    }
}
