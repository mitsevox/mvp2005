#include "common/frontend/screens/feuserprofedit.h"

#include "common/database/databaselocale.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fetkeyboard.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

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
    mIsEdit = 0;
    mPad = -1;
    mNavBar = 0;
    mSaves = 0;
    mUnk16C = 0;
}

// Finds what the screen shows and fills the lists of leagues and teams. The title says whether a
// profile is changed or a new one made.
void cFEUserProfEdit::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mTeamSpin = mCell->GetPath("X0Y1/TEAMSG")->AsSpinGroup();
    mLeagueSpin = mCell->GetPath("X0Y2/LEAGUESG")->AsSpinGroup();
    mLeagueList = mLeagueSpin->Get("LEAGUETL", true)->AsTextList();
    mTeamList = mTeamSpin->Get("TEAMTL", true)->AsTextList();
    mTeamShapes = mTeamSpin->Get("TEAMSL", true)->AsShapeList();
    mTeamList->SetExtraTeams(false);
    mTeamShapes->SetExtraTeams(false);
    mTeamList->SetFollowsOrganization(1);
    mTeamShapes->SetFollowsOrganization(1);
    mLeagueList->SetValueAt(0, 0);
    mLeagueList->SetValueAt(1, 1);
    mLeagueList->SetValueAt(2, 2);
    mLeagueList->SetValueAt(3, 3);
    mKeyboard = (cFETKeyboard*)cFEManager::Get()->GetScreen("TKEYBOARD");
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mConsoleName = mCell->GetPath("X0Y0/CONSOLENAME")->AsTextButton();
    cFEText* title = GetPath("TITLESLIDE/TITLE")->AsText();
    cFEShape* plate = GetPath("TITLESLIDE/SH1")->AsShape();
    cFEText* active = Get("ACTIVEPROFILE", true)->AsText();
    if (cFESettings::Get()->mStamp == FE_STAMP_EDIT) {
        mIsEdit = 1;
        title->SetTextId(16620);
        mProfile = cFESettings::Get()->mData.mUnk610;
        active->SetTextId(23928);
    } else {
        title->SetTextId(16616);
        mProfile = -1;
        active->SetTextId(23927);
    }
    PlaceTitle(title, plate);
}

// Offers the buttons and shows the profile. The keyboard for the name is made ready.
void cFEUserProfEdit::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    if (cFESettings::Get()->mStamp != FE_STAMP_EDIT)
        mNavBar->Add(0, 16, COMMAND_ACCEPT);
    mKeyboard->SetMaxLength(8);
    ShowProfile();
}

// Nothing to do.
void cFEUserProfEdit::OnEndFrame() {}

// Shows the name of the profile and its credits; a new one has none.
void cFEUserProfEdit::ShowInfo() {
    char text[400];
    cFEGroup* group = Get("INFO", true)->AsGroup();
    group->Get("NAME", true)->AsText()->SetText(mConsoleName->GetText());
    unsigned int credits = 0;
    if (mProfile != -1)
        credits = gDatabase->GetRowColumn(mProfile, PROFILE_CREDITS);
    sprintf(text, "%d", credits);
    group->Get("CREDITS", true)->AsText()->SetText(text);
}

// Shows the name and the team of the profile that is changed. A new one gets the first numbered
// name that no other profile has, and the team that the menus begin with.
void cFEUserProfEdit::ShowProfile() {
    unsigned short label[9];
    unsigned short text[9];
    cDatabaseTableManager* database = gDatabase;
    unsigned int team = cFESettings::GetDefaultHomeTeamKey();
    if (mIsEdit == 1) {
        database->CopyRowLabel(mProfile, label, 9);
        mConsoleName->SetText(label);
        mCell->SetCellEnabled(0, 0, false);
        team = database->GetRowWord(mProfile, 0);
        mCell->SetSelection(1, 0);
    } else {
        int i;
        int count = database->GetStoredRowCount();
        for (i = 0; i < count; i++) {
            bool isTaken = false;
            USTR_sprintf(text, gLocale->GetText(15344), i + 1);
            for (int row = 0; row < count; row++) {
                database->CopyRowLabel(row, label, 0);
                if (!USTR_strcmp(label, text)) {
                    isTaken = true;
                    break;
                }
            }
            if (!isTaken)
                break;
        }
        if (i >= count) {
            USTR_sprintf(text, gLocale->GetText(15344), count + 1);
            database->CopyRowLabel(0, label, 0);
        }
        mConsoleName->SetText(text);
        mCell->SetSelection(0, 0);
        if (database->GetStoredRowCount() < MAX_PROFILES)
            gDatabase->SetStoredReplacementRow(-1);
    }
    mTeamList->SelectTeam(team, false);
    mTeamShapes->SelectTeam(team, false);
    mLeagueList->SelectValue(database->GetTeamLevel(team));
    ShowInfo();
}

// Tells the user when another profile has the name already.
bool cFEUserProfEdit::WarnIfNameTaken(const unsigned short* name) {
    unsigned short label[9];
    cDatabaseTableManager* database = gDatabase;
    int profile = mProfile;
    for (int i = 0; i < gDatabase->GetStoredRowCount(); i++) {
        if (i != profile) {
            database->CopyRowLabel(i, label, 0);
            if (!USTR_strcmp(label, name)) {
                mPopup->Set(this, OnNameTakenAnswer, 0, 16343, 1, -1, 1, 9950, 0, 0, 0, 0, false);
                mPopup->SetOpenSound(0);
                mPopup->Open();
                return true;
            }
        }
    }
    return false;
}

// The user has read that the name is taken.
void cFEUserProfEdit::OnNameTakenAnswer(int choice, cFEMenuScreen* owner) {}

// The keyboard was closed with a name: takes it in capitals, if it is not empty and no other
// profile has it.
void cFEUserProfEdit::OnNameEntered(const unsigned short* text) {
    unsigned short name[100];
    cFEUserProfEdit* screen = (cFEUserProfEdit*)cFEManager::Get()->FindScreen("USERPROFEDIT");
    USTR_strcpy(name, text);
    CapitalizeText(name);
    screen->SetEnabled(true);
    screen->SetVisible(true);
    if (USTR_strlen(name) > 0 && !screen->WarnIfNameTaken(name))
        screen->SetProfileName(name);
}

// The keyboard was closed without a name: gives the controller back to the screen.
void cFEUserProfEdit::OnTypingCancelled() {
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
        UseProfile(screen->mProfile, screen->mPad);
    if (screen->mSaves)
        name = "SAVE";
    else
        name = "DONE";
    owner->SetQuiet(1);
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// Asks whether to save the profile, and after that whether to use it from now on, when it is not
// in use already. With nothing left to ask, the screen is left.
void cFEUserProfEdit::AskNext(int asksToSave) {
    int question = mIsEdit == 1 ? 16328 : 16329;
    if (gDatabase->GetSelectedStoredRow() != mProfile && !asksToSave) {
        unsigned short text[400];
        USTR_substitute(text, gLocale->GetText(mIsEdit == 1 ? 16340 : 16341), mConsoleName->GetText());
        mPopup->Set(this, OnActivateAnswer, 0, text, 2, -1, 1, gLocale->GetText(1000),
                    gLocale->GetText(1001), 0, 0, 0, false);
        mPopup->SkipSound();
        mPopup->Open();
    } else if (asksToSave) {
        mSaves = 0;
        mPopup->Set(this, OnSaveAnswer, 0, question, 2, -1, 1, 1000, 1001, 0, 0, 0, false);
        mPopup->SetOpenSound(1);
        mPopup->Open();
    } else {
        cFEScreenName name;
        if (mSaves)
            name = "SAVE";
        else
            name = "DONE";
        SetQuiet(1);
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// The answer to the question whether to save the profile. It is kept in any case, but only the
// first choice writes it to the memory card.
void cFEUserProfEdit::OnSaveAnswer(int choice, cFEMenuScreen* owner) {
    cFEUserProfEdit* screen = (cFEUserProfEdit*)cFEManager::Get()->FindScreen("USERPROFEDIT");
    if (screen->mIsEdit == 1) {
        gDatabase->SetRowWord(screen->mProfile, 0, screen->mTeamList->GetTeam());
        gDatabase->SetRowLabel(screen->mProfile, screen->mConsoleName->GetText());
    } else {
        screen->mProfile = gDatabase->StoreRowLabelAndWord(screen->mConsoleName->GetText(),
                                                              screen->mTeamList->GetTeam());
    }
    switch (choice) {
    case 0:
        screen->mSaves = 1;
        screen->SaveProfile();
        break;
    case 1:
        screen->mSaves = 0;
        break;
    }
    screen->AskNext(0);
}

// Asks the memory card to save the profile.
void cFEUserProfEdit::SaveProfile() {
    PrepareProfileSave(mProfile);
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
        mNavBar->Add(0, 16, COMMAND_ACCEPT);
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
        mNavBar->Add(0, 16, COMMAND_ACCEPT);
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
bool cFEUserProfEdit::OnPointer(cFEElement* element, int cell, int row, int column) {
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
    case COMMAND_ACCEPT:
        if (!mCell->GetRow()) {
            SetEnabled(false);
            mKeyboard->AskFor(OnNameEntered, OnTypingCancelled, mConsoleName->GetText(), 8,
                              cFETKeyboard::ALLOW_LETTERS | cFETKeyboard::ALLOW_DIGITS, true, 0);
        } else if (mCell->GetRow() == 3) {
            mPad = pad;
            if (!WarnIfNameTaken(mConsoleName->GetText()))
                AskNext(1);
        }
        break;
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}
