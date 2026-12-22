#include "common/frontend/screens/fefplayercontract.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"

// Releases a player from the team.
extern "C" void fn_80079564(cDatabaseTableManager* manager, unsigned int player, int);

// A popup that cannot be left without an answer.
extern "C" bool fn_8013484C(void);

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
    fn_80079564(lbl_8061930C, mUnk138, 0);
    mPopup->Set(this, Unk80476C24, fn_8013484C, 7260, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    Unk804766FC();
    Unk80476258();
    Unk80476584();
    mPopup->Unk2A0(0);
    mPopup->Open();
    mCell->SetHighlighted(false);
    SetEnabled(false);
    mPlayerInfoBar->SetEnabled(false);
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
