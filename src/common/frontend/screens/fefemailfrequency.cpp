#include "common/frontend/screens/fefemailfrequency.h"

#include "common/database/databaseemailkinds.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// The modes that a kind of message belongs to.
enum eEmailModes { MODE_DYNASTY, MODE_OWNER, MODE_BOTH };

// Starts with nothing looked up or chosen.
cFEFEmailFrequency::cFEFEmailFrequency(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mIsChanged = 0;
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
    navBar->AddBack(COMMAND_LEAVE);
    navBar->Add(0, 6666, COMMAND_ADVANCE);
    UpdateList();
}

// Lists the kinds of message that the user can turn off in this mode, each with whether it is on.
void cFEFEmailFrequency::UpdateList() {
    mCell->SetHighlightsRow(true);
    int titles[] = {7830, 7831, 7832, 7833, 7834, 7835, 7836, 7837,
                    7838, 7839, 7840, 7841, 7843, 7842, 9,    23652};
    int modes[] = {MODE_BOTH, MODE_BOTH, MODE_BOTH, MODE_BOTH, MODE_BOTH,    MODE_BOTH,
                   MODE_BOTH, MODE_BOTH, MODE_BOTH, MODE_BOTH, MODE_BOTH,    MODE_BOTH,
                   MODE_BOTH, MODE_BOTH, MODE_DYNASTY, MODE_OWNER};
    int canTurnOff[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0};
    int row = 0;
    bool isDynasty = cFESettings::Get()->IsDynasty();
    bool isOwner = cFESettings::Get()->IsOwner();
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    for (int i = 0; i < kEmailKindCount; i++) {
        bool isListed =
            canTurnOff[i] == 1 && (modes[i] == MODE_BOTH || (isOwner && modes[i] == MODE_OWNER) ||
                                   (isDynasty && modes[i] == MODE_DYNASTY));
        if (isListed) {
            unsigned int isBlocked = inbox->IsBlocked(i);
            mKinds[row] = i;
            mCell->SetCellValue(row, 0, titles[i], FEELEMENT_TEXT_BUTTON);
            mCell->SetCellValue(row, 1, GetChoice(isBlocked), FEELEMENT_TEXT_LIST);
            row++;
        }
    }
    mCell->SetRowCount(row, false);
    mCell->SetSelection(0, 1);
    mCell->SetHighlighted(true);
}

// Turns the kinds of message on or off as the list says.
void cFEFEmailFrequency::OnExited() {
    int count = mCell->GetRowCount();
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    for (int i = 0; i < count; i++) {
        cFETextList* choice = mCell->GetCell(i, 1)->Get("TL", true)->AsTextList();
        int kind = mKinds[i];
        inbox->SetBlocked(kind, choice->GetIndex() != CHOICE_ON);
    }
}

// Remembers that something was changed.
void cFEFEmailFrequency::OnSpin(cFESpinGroup* spin, bool next) {
    mIsChanged = 1;
}

// The answer to the question whether to leave without going on.
void cFEFEmailFrequency::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1)
        owner->OnNavBar(COMMAND_BACK, 0);
}

// Leaving asks first when something was changed. Going on keeps the settings.
void cFEFEmailFrequency::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_LEAVE:
        if (mIsChanged) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->Set(this, OnLeaveAnswer, 0, 13156, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
            popup->Open();
        } else {
            OnNavBar(COMMAND_BACK, 0);
        }
        break;
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_ADVANCE: {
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
