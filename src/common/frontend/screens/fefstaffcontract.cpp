#include "common/frontend/screens/fefstaffcontract.h"

#include "common/database/databaselocale.h"
#include "common/database/staff.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "realcore/realstd/ustr.h"

// Has no state of its own.
cFEFStaffContract::cFEFStaffContract(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Runs the command that was picked on the navigation bar. The accept button signs or releases the
// person, depending on which of the two it stands on.
void cFEFStaffContract::OnNavBar(int command, int pad) {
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

// Leaves the screen.
void cFEFStaffContract::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Asks whether to let the member of the staff go.
void cFEFStaffContract::AskToRelease() {
    unsigned short text[256];
    unsigned short name[64];
    FormatPersonName(name, GetStaffKind(mUnk13C), mUnk138, 1);
    USTR_substitute(text, lbl_8061977C->GetText(6727), name);
    mPopup->Set(this, Unk804CA12C, cFEPopup::MayAlwaysStay, text, 2, -1, 1,
                lbl_8061977C->GetText(1001), lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Does nothing.
void cFEFStaffContract::Unk804CA0A8() {}

// Which cell is selected: the salary, the term or one of the two buttons. The numbers are the ones
// of the players' contracts.
int cFEFStaffContract::GetSelectedButton() {
    cFEGroup* group = mCell->GetSelectedCell();
    if (group->Find("SALARY", true))
        return 0;
    if (group->Find("TERM", true))
        return 1;
    if (group->Find("RESIGNPLAYERST", true))
        return 4;
    // The last button is what is left, whether or not it is found.
    if (group->Find("RELEASEPLAYERST", true))
        return 5;
    return 5;
}

// Whether one of the two buttons is selected and not a part of the offer.
bool cFEFStaffContract::IsOnButton(cFEElement* element) {
    switch (GetSelectedButton()) {
    case 4:
    case 5:
        return true;
    default:
        return false;
    }
}

// The accept button is offered only on a row with a button.
void cFEFStaffContract::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        if (IsOnButton(grid))
            mNavBar->Add(0, 16, 3);
        else
            mNavBar->Remove(0);
    }
}

// A pick with the pointer: signs or releases the person when it is on one of those two buttons.
bool cFEFStaffContract::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell && IsOnButton(element)) {
        OnNavBar(3, 0);
        return true;
    }
    return false;
}
