#include "common/frontend/screens/fefplayercontract.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fetext.h"

extern const int gInterestTexts[];

// Has no state of its own.
cFEFPlayerContract::cFEFPlayerContract(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Runs the command that was picked on the navigation bar. The accept button signs or releases the
// player, depending on which of the two it stands on.
void cFEFPlayerContract::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        MakeOffer();
        break;
    case 2:
        AskToRelease();
        break;
    case 3:
        int button = GetSelectedButton();
        if (button == 4) {
            OnNavBar(1, pad);
        } else if (button == 5) {
            OnNavBar(2, pad);
        }
        break;
    }
}

// Moves up in the list of terms.
bool cFEFPlayerContract::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of terms.
bool cFEFPlayerContract::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of terms.
bool cFEFPlayerContract::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of terms.
bool cFEFPlayerContract::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// The selection in the list of terms is lit only while the screen has the controller.
void cFEFPlayerContract::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Leaves the screen.
void cFEFPlayerContract::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Releases the player and says so. The screen is brought up to date behind the message and takes no
// input until it is closed.
void cFEFPlayerContract::ReleasePlayer() {
    lbl_8061930C->ReleasePlayer(mUnk138, 0);
    mPopup->Set(this, Unk80476C24, cFEPopup::MayAlwaysStay, 7260, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    Unk804766FC();
    Unk80476258();
    Unk80476584();
    mPopup->SetOpenSound(0);
    mPopup->Open();
    mCell->SetHighlighted(false);
    SetEnabled(false);
    mPlayerInfoBar->SetEnabled(false);
}

// How far a value is from the end of its step in that table (Unk80476220).
int cFEFPlayerContract::Unk80476178(int value, bool byFive) {
    if (byFive)
        return 4 - value % 5;
    return 3 - value % 4;
}

// The text for a value: the table is in steps of five, or of four, from the highest down.
int cFEFPlayerContract::Unk80476220(int value, bool byFive) {
    return gInterestTexts[Unk80476134(value, byFive)];
}

// The answer to the question whether to release the player.
void cFEFPlayerContract::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPlayerContract* screen = (cFEFPlayerContract*)owner;
    screen->mCell->SetHighlighted(true);
    if (choice == 1)
        screen->ReleasePlayer();
}

// Which of the six cells is selected: the salary, the term, the status, the level, or one of the
// two buttons.
int cFEFPlayerContract::GetSelectedButton() {
    cFEGroup* group = mCell->GetSelectedCell();
    if (group->Find("SALARY", true))
        return 0;
    if (group->Find("TERM", true))
        return 1;
    if (group->Find("STATUS", true))
        return 2;
    if (group->Find("LEVEL", true))
        return 3;
    if (group->Find("RESIGNPLAYERST", true))
        return 4;
    // The last button is what is left, whether or not it is found.
    if (group->Find("RELEASEPLAYERST", true))
        return 5;
    return 5;
}

// Whether one of the two buttons is selected and not a part of the offer.
bool cFEFPlayerContract::IsOnButton(cFEElement* element) {
    switch (GetSelectedButton()) {
    case 4:
    case 5:
        return true;
    default:
        return false;
    }
}

// The accept button is offered only on a row with a button.
void cFEFPlayerContract::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        if (IsOnButton(grid))
            mNavBar->Add(0, 16, 3);
        else
            mNavBar->Remove(0);
    }
}

// A pick with the pointer: signs or releases the player when it is on one of those two buttons.
bool cFEFPlayerContract::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell && IsOnButton(element)) {
        OnNavBar(3, 0);
        return true;
    }
    return false;
}

// Another level was chosen: the lowest salary goes with it.
void cFEFPlayerContract::OnSpin(cFESpinGroup* spin, bool next) {
    float salary = mSalaryList->GetNumber();
    float lowest = mLevelList->GetIndex() != 3 ? lbl_8061930C->mSalaryBase : 300000.0f;
    mSalaryList->SetRange("$", lowest, mSalaryList->GetLastNumber(), mSalaryList->GetStep());
    mSalaryList->SetNumber(salary < lowest ? lowest : salary);
}
