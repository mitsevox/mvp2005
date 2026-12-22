#include "common/frontend/screens/fecreateaplayer.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/fetkeyboard.h"

#include <string.h>

// Tells the drawing of the player in the menus whom to show.
extern "C" void fn_803043D4(int, unsigned int player);

// Whether the menus say if the drawn player wears a hat.
extern bool gOverrideHatDecision;

// Whether the drawn player wears a hat then.
extern bool gWearingHat;

// gOverrideHatDecision as it was before the screen changed it.
extern bool lbl_806221F8;

// gWearingHat as it was before the screen changed it.
extern bool lbl_806221FC;

// The answer to the question whether to leave.
void cFECreateaplayer::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice) {
        owner->SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(owner);
    }
}

// Puts the two settings for the hat back and asks whether to leave, in other words for a player
// that is made here than for one of the game.
bool cFECreateaplayer::OnBack(int pad) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    int textId;
    gOverrideHatDecision = lbl_806221F8;
    gWearingHat = lbl_806221FC;
    if (mMode != 1)
        textId = 14958;
    else
        textId = 14999;
    popup->Set(this, OnLeaveAnswer, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
    return true;
}

// Turns to the page before.
bool cFECreateaplayer::OnPrevious(int pad) {
    mAttribSpin->OnPrevious(true);
    return true;
}

// Stops turning to the page before.
bool cFECreateaplayer::OnPreviousReleased(int pad) {
    mAttribSpin->OnPreviousReleased();
    return true;
}

// Turns to the next page.
bool cFECreateaplayer::OnNext(int pad) {
    mAttribSpin->OnNext(true);
    return true;
}

// Stops turning to the next page.
bool cFECreateaplayer::OnNextReleased(int pad) {
    mAttribSpin->OnNextReleased();
    return true;
}

// Moves up on the page. On the two pages with the strike zones the zone that is now selected lights
// up.
bool cFECreateaplayer::OnUp(int pad) {
    Unk804FC260();
    if (mGrid)
        mGrid->OnUp();
    int page = mAttribSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    if (page == 6 || page == 7)
        Unk804FBF58();
    return true;
}

// Up was let go: the page stops scrolling.
bool cFECreateaplayer::OnUpReleased(int pad) {
    if (mGrid)
        mGrid->OnUpReleased();
    return true;
}

// Moves down on the page, like OnUp.
bool cFECreateaplayer::OnDown(int pad) {
    Unk804FC260();
    if (mGrid)
        mGrid->OnDown();
    int page = mAttribSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    if (page == 6 || page == 7)
        Unk804FBF58();
    return true;
}

// Down was let go: the page stops scrolling.
bool cFECreateaplayer::OnDownReleased(int pad) {
    if (mGrid)
        mGrid->OnDownReleased();
    return true;
}

// Moves left on the page.
bool cFECreateaplayer::OnLeft(int pad) {
    if (mGrid)
        mGrid->OnLeft();
    return true;
}

// Left was let go: the page stops turning.
bool cFECreateaplayer::OnLeftReleased(int pad) {
    if (mGrid)
        mGrid->OnLeftReleased();
    return true;
}

// Moves right on the page.
bool cFECreateaplayer::OnRight(int pad) {
    if (mGrid)
        mGrid->OnRight();
    return true;
}

// Right was let go: the page stops turning.
bool cFECreateaplayer::OnRightReleased(int pad) {
    if (mGrid)
        mGrid->OnRightReleased();
    return true;
}

// The keyboard was closed without a name: the screen comes back.
void cFECreateaplayer::OnKeyboardClosed(int unused1, int unused2) {
    cFEScreen* screen = cFEManager::Get()->FindScreen("CREATEAPLAYER");
    screen->SetVisible(true);
    screen->SetEnabled(true);
}

// Opens the keyboard with the first or the last name in it, whichever row is selected.
void cFECreateaplayer::OpenKeyboard() {
    if (mGrid) {
        int field = 1;
        SetEnabled(false);
        if (!mGrid->GetRow()) {
            mKeyboard->SetText(Get("FNAMETB", true)->AsText()->GetText());
        } else {
            mKeyboard->SetText(Get("LNAMETB", true)->AsText()->GetText());
            field = 2;
        }
        mKeyboard->Start(cFETKeyboard::ALLOW_LETTERS, true, field);
    }
}

// Names the way out: one for a changed player, one for a new one.
void cFECreateaplayer::GetNextScreen(char* name) {
    name[0] = 0;
    if (cFESettings::Get()->mStamp == FE_STAMP_EDITCREATEDPLAYER)
        strcpy(name, "DONEEDIT");
    else
        strcpy(name, "DONECREATE");
}

// The boxes of the first and the last name open the keyboard.
bool cFECreateaplayer::Unk248(cFEElement* element) {
    if (!strcmp(element->mName, "FNAMETB") || !strcmp(element->mName, "LNAMETB"))
        OpenKeyboard();
    return false;
}

// Two sizes share one picture of the body; the last pictures are for all that is above them.
int cFECreateaplayer::GetHeightRow(int size) {
    switch (size) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
    case 3:
        return 2;
    case 4:
    case 5:
        return 3;
    case 6:
    case 7:
        return 4;
    case 8:
    case 9:
        return 5;
    case 10:
    case 11:
        return 6;
    case 12:
    case 13:
        return 7;
    default:
        return 7;
    }
}

// Whether the player is a pitcher and the mode is 0.
bool cFECreateaplayer::IsPitcherInMode0() {
    if (!mMode) {
        int position = lbl_8061930C->ReadAuxiliaryIntByKey(5, mPlayer);
        if (!position || position == 10)
            return true;
    }
    return false;
}

// The same for mode 2.
bool cFECreateaplayer::IsPitcherInMode2() {
    if (mMode == 2) {
        int position = lbl_8061930C->ReadAuxiliaryIntByKey(5, mPlayer);
        if (!position || position == 10)
            return true;
    }
    return false;
}

// Says what is done with which player, and tells the drawing of the player.
void cFECreateaplayer::SetPlayer(int mode, int player) {
    mMode = mode;
    mPlayer = player;
    if (mode == 1)
        fn_803043D4(1, player);
    else
        fn_803043D4(0, player);
}

// The pointer lights up the zone it is on.
bool cFECreateaplayer::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mHotColdLeft || element == mHotColdRight) {
        Unk804FC260();
        Unk804FBF58();
    }
    return false;
}

// The third, fourth and fifth pitch can only be set up when the player throws one.
void cFECreateaplayer::UpdatePitchRows() {
    if (!mPitch3List->GetValue()) {
        Get("PITCH3MOVESG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH3TRAJSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH3CONTROLSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH3VELOCSG", true)->AsSpinGroup()->SetEnabled(false);
    } else {
        Get("PITCH3MOVESG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH3TRAJSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH3CONTROLSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH3VELOCSG", true)->AsSpinGroup()->SetEnabled(true);
    }
    if (!mPitch4List->GetValue()) {
        Get("PITCH4MOVESG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH4TRAJSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH4CONTROLSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH4VELOCSG", true)->AsSpinGroup()->SetEnabled(false);
    } else {
        Get("PITCH4MOVESG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH4TRAJSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH4CONTROLSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH4VELOCSG", true)->AsSpinGroup()->SetEnabled(true);
    }
    if (!mPitch5List->GetValue()) {
        Get("PITCH5MOVESG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH5TRAJSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH5CONTROLSG", true)->AsSpinGroup()->SetEnabled(false);
        Get("PITCH5VELOCSG", true)->AsSpinGroup()->SetEnabled(false);
    } else {
        Get("PITCH5MOVESG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH5TRAJSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH5CONTROLSG", true)->AsSpinGroup()->SetEnabled(true);
        Get("PITCH5VELOCSG", true)->AsSpinGroup()->SetEnabled(true);
    }
}
