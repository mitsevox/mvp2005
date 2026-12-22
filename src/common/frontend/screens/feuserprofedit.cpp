#include "common/frontend/screens/feuserprofedit.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Turns the small letters of a text into capitals.
extern "C" void fn_800DFF5C(unsigned short* text);

// Uses a stored profile, or none for -1, with a controller.
extern "C" void fn_800E2944(int profile, int pad);

// How many letters the keyboard takes.
extern "C" void fn_8013D164(cFEScreen* keyboard, int maxLength);

// Opens the keyboard on the screen with a text in it, and says what to call when it is closed.
extern "C" void fn_8013D4CC(cFEScreen* keyboard, void (*onDone)(const unsigned short*, int),
                            void (*onCancel)(int, int), const unsigned short* text, int maxLength,
                            int, int, int);

extern "C" void fn_800E29CC(int profile);

// Starts with nothing looked up or chosen.
cFEUserProfEdit::cFEUserProfEdit(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mProfile = -1;
    mCell = 0;
    mConsoleName = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mLeagueList = 0;
    mKeyboard = 0;
    mPopup = 0;
    mUnk154 = 0;
    mUnk160 = -1;
    mNavBar = 0;
    mUnk168 = 0;
    mUnk16C = 0;
}

// Offers the buttons and shows the profile. The keyboard for the name is made ready.
void cFEUserProfEdit::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(1);
    if (cFESettings::Get()->mStamp != FE_STAMP_EDIT)
        mNavBar->Add(0, 16, 0);
    fn_8013D164(mKeyboard, 8);
    Unk804E8780();
}

// Nothing to do.
void cFEUserProfEdit::Unk240() {}

// Shows the name of the profile and its credits; a new one has none.
void cFEUserProfEdit::ShowInfo() {
    char text[400];
    cFEGroup* group = Get("INFO", true)->AsGroup();
    group->Get("NAME", true)->AsText()->SetText(mConsoleName->GetText());
    unsigned int credits = 0;
    if (mProfile != -1)
        credits = lbl_8061930C->GetRowColumn(mProfile, 8);
    sprintf(text, "%d", credits);
    group->Get("CREDITS", true)->AsText()->SetText(text);
}

// Does nothing.
void cFEUserProfEdit::Unk804E8B40() {}

// The keyboard was closed with a name: takes it in capitals, if it is not empty and no other
// profile has it.
void cFEUserProfEdit::OnNameEntered(const unsigned short* text, int unused) {
    unsigned short name[100];
    cFEUserProfEdit* screen = (cFEUserProfEdit*)cFEManager::Get()->FindScreen("USERPROFEDIT");
    USTR_strcpy(name, text);
    fn_800DFF5C(name);
    screen->SetEnabled(true);
    screen->SetVisible(true);
    if (USTR_strlen(name) > 0 && !screen->Unk804E8A30(name))
        screen->SetProfileName(name);
}

// The popup was closed: gives the controller back to the screen.
void cFEUserProfEdit::OnPopupClosed(int choice, int popup) {
    cFEScreen* screen = cFEManager::Get()->FindScreen("USERPROFEDIT");
    screen->SetEnabled(true);
    screen->SetVisible(true);
}

// Gives the profile another name on the screen.
void cFEUserProfEdit::SetProfileName(const unsigned short* name) {
    mConsoleName->SetText(name);
    ShowInfo();
}

// The answer to the question whether to use the profile from now on: with the first choice it
// belongs to the controller. Then the screen is left, through the memory card when the profile is
// to be saved.
void cFEUserProfEdit::OnActivateAnswer(int choice, cFEMenuScreen* owner) {
    cFEUserProfEdit* screen = (cFEUserProfEdit*)cFEManager::Get()->FindScreen("USERPROFEDIT");
    cFEScreenName name;
    screen->SetEnabled(true);
    screen->SetVisible(true);
    screen->mUnk16C = 0;
    if (!choice)
        fn_800E2944(screen->mProfile, screen->mUnk160);
    if (screen->mUnk168)
        name = "SAVE";
    else
        name = "DONE";
    owner->SetUnk130(1);
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// The answer to the question whether to save the profile. It is kept in any case, but only the
// first choice writes it to the memory card.
void cFEUserProfEdit::OnSaveAnswer(int choice, cFEMenuScreen* owner) {
    cFEUserProfEdit* screen = (cFEUserProfEdit*)cFEManager::Get()->FindScreen("USERPROFEDIT");
    if (screen->mUnk154 == 1) {
        lbl_8061930C->SetRowWord(screen->mProfile, 0, screen->mTeamList->GetTeam());
        lbl_8061930C->SetRowLabel(screen->mProfile, screen->mConsoleName->GetText());
    } else {
        screen->mProfile = lbl_8061930C->StoreRowLabelAndWord(screen->mConsoleName->GetText(),
                                                              screen->mTeamList->GetTeam());
    }
    switch (choice) {
    case 0:
        screen->mUnk168 = 1;
        screen->SaveProfile();
        break;
    case 1:
        screen->mUnk168 = 0;
        break;
    }
    screen->Unk804E8E54(0);
}

// Asks the memory card to save the profile.
void cFEUserProfEdit::SaveProfile() {
    fn_800E29CC(mProfile);
}

// The selection in the list of entries is lit only while the screen has the controller.
void cFEUserProfEdit::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mCell->SetHighlighted(true);
    else
        mCell->SetHighlighted(false);
}

// Moves up in the list. The accept button is offered on the first and the last entry only.
bool cFEUserProfEdit::OnUp(int pad) {
    mCell->OnUp();
    if (mCell->GetRow() + 1 == mCell->GetRowCount() || mCell->GetRow() == 0)
        mNavBar->Add(0, 16, 0);
    else
        mNavBar->Remove(0);
    return true;
}

// Up was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list. The accept button is offered on the first and the last entry only.
bool cFEUserProfEdit::OnDown(int pad) {
    mCell->OnDown();
    if (mCell->GetRow() + 1 == mCell->GetRowCount() || mCell->GetRow() == 0)
        mNavBar->Add(0, 16, 0);
    else
        mNavBar->Remove(0);
    return true;
}

// Down was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of entries.
bool cFEUserProfEdit::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of entries.
bool cFEUserProfEdit::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfEdit::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}

// A new league: the lists of team names and logos now hold its teams.
void cFEUserProfEdit::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mLeagueSpin) {
        mTeamList->SetLeague(mLeagueList->GetValue(), false);
        mTeamShapes->SetLeague(mLeagueList->GetValue(), false);
    }
}

// Opens the keyboard for the name or accepts the profile, whichever row is selected; the other
// command leaves.
void cFEUserProfEdit::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        if (!mCell->GetRow()) {
            SetEnabled(false);
            fn_8013D4CC(mKeyboard, OnNameEntered, OnPopupClosed, mConsoleName->GetText(), 8, 3, 1,
                        0);
        } else if (mCell->GetRow() == 3) {
            mUnk160 = pad;
            if (!Unk804E8A30(mConsoleName->GetText()))
                Unk804E8E54(1);
        }
        break;
    case 1: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}
