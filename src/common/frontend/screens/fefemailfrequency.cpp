#include "common/frontend/screens/fefemailfrequency.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEFEmailFrequency::cFEFEmailFrequency(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mUnk138 = 0;
}

// Finds the list of kinds in the layout.
void cFEFEmailFrequency::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
}

// Offers the way back and the button that changes how often a message is sent, and fills the list.
void cFEFEmailFrequency::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(0);
    navBar->Add(0, 6666, 2);
    UpdateList();
}

// Remembers that something was changed.
void cFEFEmailFrequency::OnSpin(cFESpinGroup* spin, bool next) {
    mUnk138 = 1;
}

// Leaving asks first when something was changed. Going on keeps the settings.
void cFEFEmailFrequency::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        if (mUnk138) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->Set(this, Unk804B0504, 0, 13156, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
            popup->Open();
        } else {
            OnNavBar(1, 0);
        }
        break;
    case 1: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case 2: {
        MarkEntered();
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Turns the selected option back.
bool cFEFEmailFrequency::OnLeft(int pad) {
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// Stops turning the selected option back.
bool cFEFEmailFrequency::OnLeftReleased(int pad) {
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Turns the selected option on.
bool cFEFEmailFrequency::OnRight(int pad) {
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// Stops turning the selected option on.
bool cFEFEmailFrequency::OnRightReleased(int pad) {
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Moves up; the option that is left stops turning.
bool cFEFEmailFrequency::OnUp(int pad) {
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    mCell->OnUp();
    return true;
}

// Up was let go: the list of kinds stops scrolling.
bool cFEFEmailFrequency::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down; the option that is left stops turning.
bool cFEFEmailFrequency::OnDown(int pad) {
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    mCell->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    mCell->OnDown();
    return true;
}

// Down was let go: the list of kinds stops scrolling.
bool cFEFEmailFrequency::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}
