#include "common/frontend/screens/fefemail.h"

#include "common/calendar.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// Starts in the folder of the new messages, with none of them picked.
cFEFEmail::cFEFEmail(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mCell(NULL),
      mTitles(NULL), mNavBar(NULL), mFolder(FEEMAILFOLDER_NEW), mLatestDay(0), mPlace(-1) {
    memset(mRows, 0, sizeof(mRows));
}

// Looks up both lists. A message that the user deleted while reading it is deleted here, and the
// one before it is selected.
void cFEFEmail::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mTitles = Get("TITLES", true)->AsGridGroup();
    cFEScreenData* data = &cFESettings::Get()->mData;
    if (data->DeletesEmail()) {
        DatabaseCompactRow email;
        int row;
        int folder;
        data->GetEmail(&email, &row, &folder, &mPlace);
        lbl_8061930C->GetEmailInbox()->SetReadExpiry(row);
        mPlace--;
    }
    data->SetDeletesEmail(false);
}

// Shows today's date and the messages. Back from reading one, the folder it was in is shown again
// and the message is selected; in the folder of the new messages, where it no longer is, that is
// the one before it.
void cFEFEmail::OnEnter() {
    unsigned short text[32];
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->Add(3, 15, COMMAND_OPTIONS);
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    FormatDate(&date, text, FEDATE_WEEKDAY);
    Get("DATE", true)->AsText()->SetText(text);
    if (cFESettings::Get()->mStamp == FE_STAMP_EMAIL) {
        DatabaseCompactRow email;
        int row;
        int place;
        cFESettings::Get()->mData.GetEmail(&email, &row, &mFolder, &place);
        if (mPlace < 0) {
            mPlace = place;
            if (mFolder == FEEMAILFOLDER_NEW)
                mPlace--;
        }
    } else {
        int level = cFESettings::Get()->mData.mUnk600;
        cFESettings::Get()->mData.mUnk038 = level;
    }
    ShowFolder();
    ShowFolderTitles();
}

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
    ShowFolder();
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
    ShowFolder();
    return true;
}

// Right was let go: the row of titles stops scrolling.
bool cFEFEmail::OnRightReleased(int pad) {
    mTitles->OnRightReleased();
    return true;
}

// Asks what to delete in the folder: the selected message, every message or nothing.
void cFEFEmail::AskWhatToDelete() {
    unsigned short text[200];
    int folderId = GetFolderTitleId(mFolder);
    DatabaseLocaleResources* resources = lbl_8061977C;
    USTR_sprintf(text, resources->GetText(7440), resources->GetText(folderId));
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnWhatToDeleteAnswer, 0, text, 3, -1, 1, resources->GetText(7441),
               resources->GetText(7442), resources->GetText(9951), 0, 0, 0);
    popup->Open();
}

// The answer to AskWhatToDelete: the user has to confirm it.
void cFEFEmail::OnWhatToDeleteAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        AskDelete(owner, false);
        break;
    case 1:
        AskDelete(owner, true);
        break;
    case 2:
        break;
    }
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
        screen->DeleteSelected();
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
        screen->DeleteAll();
        break;
    }
}

// Deletes the selected message and selects the one before it.
void cFEFEmail::DeleteSelected() {
    int place = mCell->GetRow();
    int row = mRows[place];
    if (place > 0 && mCell->GetRowCount() - 1 > 0)
        mPlace = place - 1;
    lbl_8061930C->GetEmailInbox()->SetReadExpiry(row);
    ShowFolder();
    ShowFolderTitles();
}

// Deletes every message of the folder except the ones that came today.
void cFEFEmail::DeleteAll() {
    cDatabaseTableManager* database = lbl_8061930C;
    cSeason* season = cSeason::Get();
    DatabaseEmailInbox* inbox = database->GetEmailInbox();
    int count = mCell->GetRowCount();
    int today = season->GetCurrentDay();
    for (int i = 0; i < count; i++) {
        int row = mRows[i];
        if (database->GetCompactRow(row)->mTiming.mDay < today)
            inbox->SetReadExpiry(row);
    }
    ShowFolder();
    ShowFolderTitles();
}

// Asks where to go: to the requests, to how often emails arrive, or nowhere.
void cFEFEmail::AskOptions() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnOptionsAnswer, 0, 0, 3, -1, 1, 7439, 7438, 9951, 0, 0, 0);
    popup->Open();
}

// The answer to AskOptions: opens the requests or how often emails arrive.
void cFEFEmail::OnOptionsAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0: {
        cFEScreenName name;
        name = "REQUEST";
        owner->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name.mText, owner);
        break;
    }
    case 1: {
        cFEScreenName name;
        name = "FREQUENCY";
        owner->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name.mText, owner);
        break;
    }
    case 2:
        break;
    }
}

// Goes back, deletes or shows the options. Going back clears the player and the team that a message
// may have picked for another screen, and remembers the day of the newest message.
void cFEFEmail::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        cFEScreenData* data = &cFESettings::Get()->mData;
        data->SetUnk600(data->mUnk038);
        data->mUnk070 = 0;
        data->mUnk06C = 0;
        data->SetUnk064(1, mLatestDay);
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_DELETE:
        AskWhatToDelete();
        break;
    case COMMAND_OPTIONS:
        AskOptions();
        break;
    }
}

// Fills the list with the messages of the folder, the newest first: an icon for the sender, the
// subject and the day it came. An empty folder has one row that says so and nothing to open or
// delete.
void cFEFEmail::ShowFolder() {
    cDatabaseTableManager* database = lbl_8061930C;
    mTitles->SetSelection(0, mFolder);
    int total = database->CountCompactRows();
    int count = CountEmails(mFolder);
    if (count == 0) {
        mCell->SetRowCount(1, false);
        mCell->Init();
        mCell->SetCellVisible(0, 2, false);
        mCell->SetCellText(0, 1, lbl_8061977C->GetText(7505), FEELEMENT_TEXT);
        mCell->SetCellText(0, 3, lbl_8061977C->GetText(7505), FEELEMENT_TEXT);
        mCell->SetCellVisible(0, 3, false);
        mCell->SetRow(0);
        mNavBar->Remove(2);
        mNavBar->Remove(0);
    } else {
        mCell->SetRowCount(count, false);
        mCell->Init();
        mCell->SetColumn(1);
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        int found = 0;
        int i;
        for (i = 0; i < total; i++) {
            int row = total - i - 1;
            DatabaseCompactRow* email = database->GetCompactRow(row);
            if (email->mTiming.mExpiry == 0 && IsEmailInFolder(mFolder, email))
                mRows[found++] = row;
            if (email->mTiming.mDay > mLatestDay)
                mLatestDay = email->mTiming.mDay;
        }
        for (i = 0; i < count; i++) {
            char icon[100];
            unsigned short dateText[32];
            unsigned short subject[256];
            DatabaseCompactRow* email = database->GetCompactRow(mRows[i]);
            const DatabaseEmailKind* kind = inbox->GetKind(email->mFlags.mKind);
            sprintf(icon, "%d", GetEmailIcon(kind->GetPicture(*email)));
            mCell->SetCellText(i, 0, icon, FEELEMENT_TEXT);
            kind->GetSubjectText(*email, subject, sizeof(subject));
            mCell->SetCellText(i, 1, subject, FEELEMENT_TEXT);
            mCell->SetCellVisible(i, 2, false);
            PackedCalendarDate date = GetDayDate(email->mTiming.mDay);
            FormatDate(&date, dateText, FEDATE_SHORT);
            mCell->SetCellText(i, 3, dateText, FEELEMENT_TEXT);
        }
        int place = mPlace;
        if (place < 0 || place >= mCell->GetRowCount())
            place = 0;
        mCell->SetRow(place);
        mNavBar->Add(2, 1562, COMMAND_DELETE);
        mNavBar->Add(0, 7443);
        mCell->SetVisible(true);
        mCell->SetHighlighted(true);
    }
}

// Gives the text id of a folder's name.
int cFEFEmail::GetFolderTitleId(int folder) {
    int textId = 0;
    switch (folder) {
    case FEEMAILFOLDER_NEW:
        textId = 17854;
        break;
    case FEEMAILFOLDER_PLAYERS:
        textId = 8091;
        break;
    case FEEMAILFOLDER_TEAM:
        textId = 7513;
        break;
    case FEEMAILFOLDER_LEAGUE:
        textId = 17855;
        break;
    }
    return textId;
}

// Shows the names of the four folders, each with the number of its messages behind it.
void cFEFEmail::ShowFolderTitles() {
    unsigned short title[128];
    unsigned short format[16];
    unsigned short number[16];
    for (int i = 0; i < 4; i++) {
        int count = CountEmails(i);
        USTR_strcpy(title, lbl_8061977C->GetText(GetFolderTitleId(i)));
        if (count) {
            USTR_frombytes(format, (const unsigned char*)"(%d)");
            USTR_sprintf(number, format, count);
            AppendText(title, number);
        }
        mTitles->SetCellText(0, i, title, FEELEMENT_TEXT_BUTTON);
    }
}

// Hands a message of the list to EMAILITEM, with its place, so that it is selected again later.
void cFEFEmail::PassEmail(int row) {
    DatabaseCompactRow* email = lbl_8061930C->GetCompactRow(mRows[row]);
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->SetEmail(*email, mRows[row], mFolder, row);
    cFESettings::Get()->mData.SetDeletesEmail(false);
}

// Opens the selected message.
bool cFEFEmail::OnAccept(int pad) {
    int row = mCell->GetRow();
    if (row >= 0 && CountEmails(mFolder)) {
        cFEScreenName name;
        name = "EMAILITEM";
        PassEmail(row);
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
        PassEmail(column);
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if (element == mTitles) {
        mTitles->GetCell(0, mFolder)->SetHighlighted(false);
        mFolder = value;
        ShowFolder();
    } else {
        return false;
    }
    return true;
}
