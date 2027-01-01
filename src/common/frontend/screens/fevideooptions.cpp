#include "common/frontend/screens/fevideooptions.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fespingroup.h"
#include "common/audio/audio.h"

// The list and the popup are found when the screen comes up.
cFEVideoOptions::cFEVideoOptions(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), cFECardAccess(false) {
    mCell = 0;
    mPopup = 0;
    mChoice = 0;
    mLastChoice = 0;
    mChoiceCount = 0;
    mUnk194 = 0;
    mIsChanged = 0;
}

// Has nothing of its own to give back.
cFEVideoOptions::~cFEVideoOptions() {}

// Offers the buttons of the screen and finds the list of options.
void cFEVideoOptions::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->Add(0, 8161);
    navBar->Add(2, 15216);
    mCell = Get("CELL", true)->AsGridGroup();
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    OnOptionsChanged();
}

// Has nothing of its own to do each frame.
void cFEVideoOptions::Update() {
    cFEMenuScreen::Update();
}

// Goes on to the next screen.
bool cFEVideoOptions::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Asks first when something was changed, else leaves the screen.
bool cFEVideoOptions::OnBack(int pad) {
    if (mIsChanged) {
        mPopup->Set(this, OnDiscardAnswer, MayNotLeave, 13156, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFEScreenName name;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// Meant to put the options back, but what it calls is empty.
bool cFEVideoOptions::OnButton2(int pad) {
    FrontendAudio::Get()->Play(157);
    OnOptionsChanged();
    return true;
}

// Always false, as for any screen.
bool cFEVideoOptions::OnClick(cFEElement* element) {
    return false;
}

// Does nothing.
void cFEVideoOptions::OnOptionsChanged() {}

// Does nothing.
void cFEVideoOptions::OnChoiceChanged() {}

// Moves up in the list of options.
bool cFEVideoOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of options stops scrolling.
bool cFEVideoOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of options.
bool cFEVideoOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of options stops scrolling.
bool cFEVideoOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Turns the choice in the selected row back. The first row has one of its own, but nothing sets how
// many choices it has: the step divides by 0.
bool cFEVideoOptions::OnLeft(int pad) {
    if (mCell->GetRow() == 0) {
        mLastChoice = mChoice;
        mChoice = (mChoice + (mChoiceCount - 1)) % mChoiceCount;
        OnChoiceChanged();
    } else {
        mCell->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnPrevious(true);
    }
    return true;
}

// Left was let go: the choice in the selected row stops turning back. The first row has none.
bool cFEVideoOptions::OnLeftReleased(int pad) {
    if (mCell->GetRow())
        mCell->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Turns the choice in the selected row on. The first row divides by 0, as in OnLeft.
bool cFEVideoOptions::OnRight(int pad) {
    if (mCell->GetRow() == 0) {
        mLastChoice = mChoice;
        mChoice = (mChoice + 1) % mChoiceCount;
        OnChoiceChanged();
    } else {
        mCell->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnNext(true);
    }
    return true;
}

// Right was let go: the choice in the selected row stops turning on. The first row has none. It looks
// for "SG1" where the other three look for "SG".
bool cFEVideoOptions::OnRightReleased(int pad) {
    if (mCell->GetRow())
        mCell->GetSelectedCell()->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Leaves the name alone: the layout decides.
void cFEVideoOptions::GetNextScreen(char* name) {}

// Does nothing.
void cFEVideoOptions::DiscardChanges() {}

// The second answer leaves without keeping what was changed.
void cFEVideoOptions::OnDiscardAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1: {
        ((cFEVideoOptions*)owner)->DiscardChanges();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name, owner);
        break;
    }
    }
}
