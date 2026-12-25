#include "common/frontend/screens/fesaveleague.h"

#include "common/database/databaselocale.h"
#include "common/database/season.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/febutton.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"

extern bool lbl_8061A48C;

// Takes what is done, with which data and with which file from the settings.
cFESaveLeague::cFESaveLeague(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mPopup(0) {
    cFEScreenData* data = &cFESettings::Get()->mData;
    mAction = data->mSaveAction;
    mSections = data->mSaveSections;
    mFileName = data->mSaveFileName;
}

// Puts what is done and the name of the file on the line that saves, and shows the menu for a
// dynasty or for an owner under a title.
void cFESaveLeague::OnEnter() {
    unsigned short title[32];
    unsigned short format[32];
    const unsigned short* action = 0;
    switch (mAction) {
    case cFECardAccess::ACTION_LOAD:
        action = lbl_8061977C->GetText(1561);
        break;
    case cFECardAccess::ACTION_SAVE:
        action = lbl_8061977C->GetText(1560);
        break;
    case cFECardAccess::ACTION_DELETE:
        action = lbl_8061977C->GetText(1562);
        break;
    case cFECardAccess::ACTION_UNK3:
        action = lbl_8061977C->GetText(1544);
        break;
    }
    if (mFileName) {
        if (cFESettings::Get()->IsOwner()) {
            USTR_frombytes(format, (const unsigned char*)"%s");
            USTR_sprintf(title, format, lbl_8061977C->GetText(22337));
        } else if (cFESettings::Get()->IsDynasty()) {
            USTR_frombytes(format, (const unsigned char*)"%s");
            USTR_sprintf(title, format, lbl_8061977C->GetText(17965));
        } else {
            USTR_frombytes(format, (const unsigned char*)"%s %s");
            USTR_sprintf(title, format, action, mFileName);
        }
    } else {
        USTR_strcpy(title, action);
    }
    Get("TITLE", true)->AsText()->SetText(title);
    PlaceTitle(Get("TITLE", true)->AsText(), Get("SH1", true)->AsShape());
    if (mFileName) {
        USTR_frombytes(format, (const unsigned char*)"%s %s");
        USTR_sprintf(title, format, action, mFileName);
    } else {
        USTR_strcpy(title, action);
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    navBar->SetEnabled(true);
    if (cFESettings::Get()->IsDynasty()) {
        mMenu = Get("FRANCHISE", true)->AsGridGroup();
        Get("DYNASTY", true)->SetVisible(true);
        Get("OWNER", true)->SetVisible(false);
    } else if (cFESettings::Get()->IsOwner()) {
        mMenu = Get("OWNERMODE", true)->AsGridGroup();
        Get("DYNASTY", true)->SetVisible(false);
        Get("OWNER", true)->SetVisible(true);
    }
    mMenu->SetVisible(true);
    mMenu->Get("SAVEFILE", true)->AsTextButton()->SetText(title);
    if (cFESettings::Get()->IsOwner())
        mMenu->Get("DELETEFILE", true)->AsTextButton()->SetTextId(13617);
    if (cFESettings::Get()->IsFranchise() && cSeason::Get()->IsSpringTraining()) {
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
        cFESettings::Get()->mData.SetUnk600(0);
        topBar->ShowTeam();
        topBar->SetVisible(false);
    }
    if (cFESettings::Get()->IsFranchise()) {
        cSeason* season = cSeason::Get();
        if (season->mStop == SEASON_STOP_END_OF_REGULAR_SEASON ||
            season->mStop == SEASON_STOP_END_OF_PLAYOFFS ||
            season->mStop == SEASON_STOP_END_OF_SPRING_TRAINING) {
            season->mState = SEASON_IDLE;
            season->mStop = SEASON_STOP_NONE;
            season->mPlayer = 0;
        }
        if (!cSeason::Get()->IsReadyToPlay()) {
            mMenu->SetCellEnabled(0, 0, false);
            mMenu->SetRow(1);
        }
    }
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    mPopup->SetOpenSound(0);
}

// Nothing of its own to give back.
cFESaveLeague::~cFESaveLeague() {}

// Picks the line that is selected.
bool cFESaveLeague::OnAccept(int pad) {
    Pick();
    return true;
}

// Back to the screen before it.
bool cFESaveLeague::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves the selection.
bool cFESaveLeague::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFESaveLeague::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFESaveLeague::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFESaveLeague::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Tells the screen that saves or deletes what to do, and goes to the one the line is named for.
void cFESaveLeague::GetNextScreen(char* name) {
    cFEElement* line = mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true);
    if (strcmp(line->mName, "SAVEFILE") == 0)
        cFESettings::Get()->mData.SetUnk4C4(mAction, mSections, 0, mFileName);
    else if (strcmp(line->mName, "DELETEFILE") == 0)
        cFESettings::Get()->mData.SetUnk4C4(cFECardAccess::ACTION_DELETE, mSections, 0, mFileName);
    strncpy(name, line->mName, 16);
}

// The pointer picks a line.
bool cFESaveLeague::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        Pick();
        return true;
    }
    return false;
}

// Quitting and retiring are asked about first.
void cFESaveLeague::Pick() {
    if (strcmp(mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, "QUIT") == 0)
        AskToQuit();
    else if (strcmp(mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                    "RETIRE") == 0)
        AskToRetire();
    else
        cFEManager::Get()->GoToNextScreen(this);
}

// Asks whether to go to the main menu.
void cFESaveLeague::AskToQuit() {
    mPopup->SetOpenSound(1);
    int textId = 29;
    if (cFESettings::Get()->IsDynasty())
        textId = 20410;
    else if (cFESettings::Get()->IsOwner())
        textId = 22336;
    mPopup->Set(this, OnQuit, cFEPopup::IgnoreBack, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
    mPopup->Open();
}

// Ends the season and leaves.
void cFESaveLeague::OnQuit(int choice, cFEMenuScreen* owner) {
    if (lbl_8061A48C)
        choice = 1;
    switch (choice) {
    case 0:
        break;
    case 1:
        cSeason::Get()->End(1);
        owner->SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(owner);
        break;
    }
}

// Asks whether to end the owner's career.
void cFESaveLeague::AskToRetire() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, OnRetire, cFEPopup::IgnoreBack, 23700, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
    mPopup->Open();
}

// Leaves for good.
void cFESaveLeague::OnRetire(int choice, cFEMenuScreen* owner) {
    if (lbl_8061A48C)
        choice = 1;
    switch (choice) {
    case 0:
        break;
    case 1:
        owner->SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(owner);
        break;
    }
}
