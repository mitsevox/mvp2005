#include "common/frontend/screens/fefviewstaff.h"

#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fesimprogress.h"
#include "common/audio/audio.h"

// Starts with nothing looked up or chosen.
cFEFViewStaff::cFEFViewStaff(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mCell = 0;
    mPopup = 0;
    mNavBar = 0;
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
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position)
        mStaffIds[position] = 0;
}

// Has nothing of its own to do each frame.
void cFEFViewStaff::Update() {
    cFEMenuScreen::Update();
}

// Stops loading pictures.
void cFEFViewStaff::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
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

// The pointer selects a person.
bool cFEFViewStaff::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mCell)
        mCell->SetRow(column);
    return false;
}

// Shows the person who is now selected.
void cFEFViewStaff::OnGridMove(cFEGridGroup* grid) {
    OnPicked(grid);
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
        return STAFF_MLB_MANAGER;
    case 1:
        return STAFF_MINORS_MANAGER;
    case 2:
        return STAFF_MLB_HITTINGCOACH;
    case 3:
        return STAFF_MINORS_HITTINGCOACH;
    case 4:
        return STAFF_MLB_PITCHINGCOACH;
    case 5:
        return STAFF_MINORS_PITCHINGCOACH;
    case 6:
        return STAFF_MLB_SCOUT;
    case 7:
        return STAFF_MINORS_SCOUT;
    case 8:
        return STAFF_AMATEUR_SCOUT;
    case 9:
        return STAFF_TRAINER;
    }
    return STAFF_TRAINER;
}

// The screen cannot be left while a position is open. The button for the staff depends on where the
// screen was opened from.
void cFEFViewStaff::UpdateNavBar() {
    if (Unk804C7F30())
        mNavBar->Remove(1);
    else
        mNavBar->AddBack(0);
    if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO)
        mNavBar->Add(2, 19874, 2);
    else
        mNavBar->Add(0, 23302, 1);
}

// Another team was chosen: lists its staff and shows the selected person.
void cFEFViewStaff::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mStaff) {
        UpdateList();
        ShowSelectedPerson();
    }
}

// Leaves the staff for the screen it was opened from. In the off-season that needs an answer first.
void cFEFViewStaff::GoBack() {
    cFEScreenName name;
    if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO) {
        name = "BACK_ORGINFO";
        cFESettings::Get()->mData.mUnk034 = 0;
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else {
        if (cSeason::Get()->IsOffseason()) {
            AskContinue();
        } else {
            name = "BACK";
            cFESettings::Get()->mData.mUnk034 = 0;
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
}

// Asks before going on, in other words when a position is still open.
void cFEFViewStaff::AskContinue() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, Unk804C8544, 0, Unk804C7F30() ? 23721 : 23941, 2, -1, 1, 1001, 1000, 0, 0, 0,
               0);
    popup->Open();
}

// Waits for the part of the off-season that comes next.
void cFEFViewStaff::WaitForNextStage() {
    FrontendAudio::Get()->Play(157);
    cFESimProgress* simProgress = (cFESimProgress*)cFEManager::Get()->GetScreen("SIMPROGRESS");
    simProgress->SetEndCallback(OnSimulationDone);
    simProgress->WaitForNextStage();
}

// The days are over: goes back to the off-season.
void cFEFViewStaff::OnSimulationDone(int cancelled, int value) {
    cFEFViewStaff* screen = (cFEFViewStaff*)cFEManager::Get()->GetScreen("FVIEWSTAFF");
    cFEScreenName name;
    name = "OS_BACK";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}

// Opens the screen about the organization.
void cFEFViewStaff::GoToOrganization() {
    cFEScreenName name;
    name = "ORGINFO";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Shows the person who was picked.
void cFEFViewStaff::OnPicked(cFEElement* element) {
    ShowSelectedPerson();
}
