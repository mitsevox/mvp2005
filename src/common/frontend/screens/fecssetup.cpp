#include "common/frontend/screens/fecssetup.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fetkeyboard.h"
#include "realcore/realstd/ustr.h"

// No part is chosen yet.
cFECsSetup::cFECsSetup(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPicture = 0;
    mTitle = 0;
    mRename = 0;
    mSetup = 0;
    mCollection = 0;
    mNavBar = 0;
    mKeyboard = 0;
    mChanged = 0;
    for (int i = 0; i < kNumStadiumParts; i++)
        mParts[i].Clear();
    mCollection = lbl_8061930C->GetOwnerStadium();
}

// Finds the parts of the layout, and pairs the parts of the ballpark with the rows of the menu.
void cFECsSetup::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mSetup = Get("SETUP", true)->AsGridGroup();
    mPicture = Get("PIC", true)->AsShape();
    mTitle = Get("TITLE", true)->AsText();
    mKeyboard = (cFETKeyboard*)cFEManager::Get()->GetScreen("TKEYBOARD");
    mRename = mSetup->GetCell(0, 0)->Get("RENAME", true)->AsTextButton();
    mRename->Unk158(9);
    mRename->SetCursor(20, 4);
    for (int i = 0; i < mSetup->GetRowCount(); i++) {
        mParts[i].mOptions = mCollection->GetOptions(i);
        mParts[i].mSpin =
            mSetup->GetCell(i, 0)->GetType(FEELEMENT_SPIN_GROUP, true)->AsSpinGroup();
        mParts[i].mList = mParts[i].mSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    }
}

// Fills the lists of the parts. Two parts need more seats before the user can change them, and say
// so until then.
void cFECsSetup::OnEnter() {
    cFEMenuScreen::OnEnter();
    for (int i = 0; i < kNumStadiumParts; i++)
        FillList(mParts[i].mOptions, mParts[i].mList);
    cStadiumNames* names = (cStadiumNames*)mParts[0].mOptions;
    mRename->SetCut(true, 1);
    mRename->SetText(names->GetTypedName());
    ShowRename(names->GetSelection() == 0);
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->Add(0, 6666, COMMAND_ACCEPT);
    mNavBar->Add(2, 16345, COMMAND_RENAME);
    cFEGroup* cell = mSetup->GetCell(7, 0)->AsGroup();
    unsigned short text[100];
    if (mCollection->GetUpgrade(1)->GetLevel() <= 2) {
        USTR_sprintf(text, lbl_8061977C->GetText(5612), 4);
        mSetup->SetCellEnabled(7, 0, false);
        cell->Get("NEEDS", true)->AsText()->SetText(text);
        cell->Get("NEEDS", true)->SetVisible(true);
        cell->GetType(FEELEMENT_SPIN_GROUP, true)->SetVisible(false);
    } else {
        cell->Get("NEEDS", true)->SetVisible(false);
    }
    cell = mSetup->GetCell(6, 0)->AsGroup();
    if (mCollection->GetUpgrade(1)->GetLevel() <= 3) {
        USTR_sprintf(text, lbl_8061977C->GetText(5612), 5);
        mSetup->SetCellEnabled(6, 0, false);
        cell->Get("NEEDS", true)->AsText()->SetText(text);
        cell->Get("NEEDS", true)->SetVisible(true);
        cell->GetType(FEELEMENT_SPIN_GROUP, true)->SetVisible(false);
    } else {
        cell->Get("NEEDS", true)->SetVisible(false);
    }
    ShowSelectedPart(0);
}

// Puts the options of a part into its list and shows the one that is picked.
void cFECsSetup::FillList(cStadiumOptions* options, cFETextList* list) {
    int count = options->Count();
    list->Clear();
    for (int i = 0; i < count; i++)
        list->Add(options->GetOption(i), 0);
    int selection = options->GetSelection();
    list->SetIndex(selection);
}

// The tenth row of the menu can be used only when the ninth part of the stadium is not the first
// choice.
void cFECsSetup::Update() {
    cFEMenuScreen::Update();
    if (!mParts[8].mList->GetIndex())
        mSetup->SetCellEnabled(9, 0, false);
    else
        mSetup->SetCellEnabled(9, 0, true);
}

// Stops loading pictures.
void cFECsSetup::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The user picked something else for a part of the ballpark: shows that part.
void cFECsSetup::OnSpin(cFESpinGroup* spin, bool next) {
    mChanged = 1;
    for (int i = 0; i < kNumStadiumParts; i++) {
        if (mParts[i].mSpin == spin) {
            ShowSelectedPart(i);
            break;
        }
    }
}

// Shows the name that the user types in place of the list of names, or the other way round.
void cFECsSetup::ShowRename(bool show) {
    mParts[0].mList->SetVisible(!show);
    mRename->SetVisible(show);
    mSetup->GetCell(0, 0)->Get("BUTTON", true)->SetVisible(show);
}

// Shows a picture of the selected part as it is set up, and its title. For the name of the ballpark
// that is the name itself, which can be typed when the first one of the list is picked.
void cFECsSetup::ShowSelectedPart(int part) {
    int level = mParts[part].mList->GetIndex();
    cOnDemandManager::Get()->LoadSetupPart(mPicture, part, level);
    if (part != 0)
        mSetup->GetCell(0, 0)->Get("BUTTON", true)->SetVisible(false);
    if (part == 0) {
        if (mParts[part].mList->GetIndex() == 0) {
            mTitle->SetText(mRename->GetText());
            mNavBar->Add(2, 16345, COMMAND_RENAME);
            ShowRename(true);
        } else {
            mTitle->SetText(mParts[part].mList->GetTextAt(mParts[part].mList->GetIndex()));
            mNavBar->Remove(2);
            if (mRename->IsVisible())
                ShowRename(false);
        }
    } else {
        mTitle->SetTextId(mParts[part].mOptions->GetTitle());
        mNavBar->Remove(2);
    }
}

// Keeps what was picked for each part, and the name that was typed.
void cFECsSetup::OnExited() {
    for (int i = 0; i < kNumStadiumParts; i++) {
        int index = mParts[i].mList->GetIndex();
        mParts[i].mOptions->SetSelection(index);
    }
    if (mParts[0].mList->GetIndex() == 0)
        ((cStadiumNames*)mParts[0].mOptions)->SetTypedName(mRename->GetText());
}

// Leaves the screen, after a question when something was changed, or keeps the changes and goes on.
// The last command has the user type a name.
void cFECsSetup::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_LEAVE:
        mChanged = 0;
        // fall through
    case COMMAND_BACK:
        if (mChanged) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->Set(this, OnLeaveAnswer, 0, 13156, 2, -1, 1, 9951, 9950, 0, 0, 0, false);
            popup->Open();
        } else {
            if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS))
                name = "BACK";
            else
                name = "OM_BACK";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    case COMMAND_ACCEPT:
        MarkEntered();
        if (cFESettings::Get()->GetStamp() == FE_STAMP_TEAMGOALSMODE_TEAM_SELECT) {
            cFESettings::Get()->mData.SetStaffDraftMode(0);
            cFESettings::Get()->mData.SetFantasyDraftMode(0);
            name = "ADVANCE";
        } else if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
            name = "BACK";
        } else {
            name = "OM_BACK";
        }
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_RENAME:
        mKeyboard->AskFor(OnNameEntered, 0, mRename->GetText(), 20, 9, true, 4);
        break;
    }
}

// The keyboard was closed: hands the new name of the stadium to the screen.
void cFECsSetup::OnNameEntered(const unsigned short* name) {
    ((cFECsSetup*)cFEManager::Get()->GetScreen("CSSETUP"))->SetName(name);
}

// The keyboard has a new name for the ballpark: shows it.
void cFECsSetup::SetName(const unsigned short* name) {
    mChanged = 1;
    mTitle->SetText(name);
    mRename->SetText(name);
}

// The user answered: the second answer leaves the screen without keeping the changes.
void cFECsSetup::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1)
        owner->OnNavBar(COMMAND_LEAVE, 0);
}

// Moves down in the menu.
bool cFECsSetup::OnDown(int pad) {
    mSetup->OnDown();
    ShowSelectedPart(mSetup->GetRow());
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFECsSetup::OnDownReleased(int pad) {
    mSetup->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFECsSetup::OnUp(int pad) {
    mSetup->OnUp();
    ShowSelectedPart(mSetup->GetRow());
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFECsSetup::OnUpReleased(int pad) {
    mSetup->OnUpReleased();
    return true;
}

// Moves right in the menu.
bool cFECsSetup::OnRight(int pad) {
    mSetup->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFECsSetup::OnRightReleased(int pad) {
    mSetup->OnRightReleased();
    return true;
}

// Moves left in the menu.
bool cFECsSetup::OnLeft(int pad) {
    mSetup->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFECsSetup::OnLeftReleased(int pad) {
    mSetup->OnLeftReleased();
    return true;
}
