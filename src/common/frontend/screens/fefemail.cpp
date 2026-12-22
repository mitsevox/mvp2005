#include "common/frontend/screens/fefemail.h"

#include "common/database/databaselocale.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "realcore/realstd/ustr.h"

// Appends one text to another.
extern "C" void fn_800DFF0C(unsigned short* text, const unsigned short* suffix);

int CountEmails(int folder);

// The titles are lit only while the screen has the controller, and so are the messages when there
// are any.
void cFEFEmail::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled) {
        if (CountEmails(mFolder) > 0)
            mCell->SetHighlighted(true);
        else
            mCell->SetHighlighted(false);
        mTitles->SetHighlighted(true);
    } else {
        mCell->SetHighlighted(false);
        mTitles->SetHighlighted(false);
    }
}

// Moves up in the list of messages.
bool cFEFEmail::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of messages stops scrolling.
bool cFEFEmail::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of messages.
bool cFEFEmail::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of messages stops scrolling.
bool cFEFEmail::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Shows the folder before; the first one follows on the last.
bool cFEFEmail::OnLeft(int pad) {
    mTitles->OnLeft();
    mFolder = (mFolder + 3) % 4;
    Unk804AC564();
    return true;
}

// Left was let go: the row of titles stops scrolling.
bool cFEFEmail::OnLeftReleased(int pad) {
    mTitles->OnLeftReleased();
    return true;
}

// Shows the next folder; the last one is followed by the first.
bool cFEFEmail::OnRight(int pad) {
    mTitles->OnRight();
    mFolder = (mFolder + 1) % 4;
    Unk804AC564();
    return true;
}

// Right was let go: the row of titles stops scrolling.
bool cFEFEmail::OnRightReleased(int pad) {
    mTitles->OnRightReleased();
    return true;
}

// Asks whether to delete the selected message, or every message of the folder.
void cFEFEmail::AskDelete(cFEMenuScreen* owner, int all) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    if (all)
        popup->Set(owner, OnDeleteAllAnswer, 0, 7432, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    else
        popup->Set(owner, OnDeleteAnswer, 0, 7486, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to the question whether to delete the selected message.
void cFEFEmail::OnDeleteAnswer(int choice, cFEMenuScreen* owner) {
    cFEFEmail* screen = (cFEFEmail*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        screen->Unk804AC114();
        break;
    }
}

// The answer to the question whether to delete every message of the folder.
void cFEFEmail::OnDeleteAllAnswer(int choice, cFEMenuScreen* owner) {
    cFEFEmail* screen = (cFEFEmail*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        screen->Unk804AC1C0();
        break;
    }
}

// Asks where to go: to the requests, to how often emails arrive, or nowhere.
void cFEFEmail::AskOptions() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, Unk804AC348, 0, 0, 3, -1, 1, 7439, 7438, 9951, 0, 0, 0);
    popup->Open();
}

// Shows the names of the four folders, each with the number of its messages behind it.
void cFEFEmail::ShowFolderTitles() {
    unsigned short title[128];
    unsigned short format[16];
    unsigned short number[16];
    for (int i = 0; i < 4; i++) {
        int count = CountEmails(i);
        USTR_strcpy(title, lbl_8061977C->GetText(Unk804ACAFC(i)));
        if (count) {
            USTR_frombytes(format, (const unsigned char*)"(%d)");
            USTR_sprintf(number, format, count);
            fn_800DFF0C(title, number);
        }
        mTitles->SetCellText(0, i, title, FEELEMENT_TEXT_BUTTON);
    }
}

// Opens the selected message.
bool cFEFEmail::OnAccept(int pad) {
    int row = mCell->GetRow();
    if (row >= 0 && CountEmails(mFolder)) {
        cFEScreenName name;
        name = "EMAILITEM";
        Unk804ACD0C(row);
        cFEManager::Get()->GoToScreen(name.mText, this);
        return true;
    }
    return false;
}

// The pointer opens a message or changes to another folder.
bool cFEFEmail::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell && CountEmails(mFolder)) {
        cFEScreenName name;
        name = "EMAILITEM";
        Unk804ACD0C(column);
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if (element == mTitles) {
        mTitles->GetCell(0, mFolder)->SetHighlighted(false);
        mFolder = value;
        Unk804AC564();
    } else {
        return false;
    }
    return true;
}
