#include "common/frontend/screens/feuserprofselect.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEUserProfSelect::cFEUserProfSelect(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mProfiles = 0;
    mInfo = 0;
    mPurpose = FOR_USE;
}

// Finds the lists. What the screen is for depends on where it was opened from.
void cFEUserProfSelect::Init() {
    cFEMenuScreen::Init();
    mProfiles = Get("PROFILES", true)->AsGridGroup();
    mProfiles->SetHighlightsRow(true);
    mInfo = Get("INFO", true)->AsGroup();
    if (cFESettings::Get()->mStamp == FE_STAMP_EDIT) {
        mPurpose = FOR_EDIT;
    } else if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SAVE_TO_DB_ON_ACCEPT)) {
        mPurpose = FOR_SAVE;
    }
}

// Offers the buttons, lists the profiles and selects the one in use. The title and the line over
// that profile say what the choice is for.
void cFEUserProfSelect::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->Add(0, 16, COMMAND_ACCEPT);
    int profile = lbl_8061930C->GetSelectedStoredRow();
    ShowProfile(profile, Get("INFO", true)->AsGroup());
    ShowProfiles();
    if (profile == -1)
        mProfiles->SetSelection(0, 0);
    cFEGroup* slide = Get("TITLESLIDE", true)->AsGroup();
    cFEText* title = slide->GetType(FEELEMENT_TEXT, true)->AsText();
    cFEShape* plate = slide->GetType(FEELEMENT_SHAPE, true)->AsShape();
    cFEText* active = Get("ACTIVE", true)->AsText();
    if (mPurpose == FOR_USE) {
        mProfiles->SetSelection(profile + 1, 0);
        title->SetTextId(16332);
        active->SetTextId(23942);
    } else {
        if (profile != -1)
            mProfiles->SetSelection(profile, 0);
        if (mPurpose == FOR_EDIT) {
            title->SetTextId(16335);
            active->SetTextId(23928);
        } else {
            title->SetTextId(16337);
            active->SetTextId(23943);
        }
    }
    PlaceTitle(title, plate);
    mProfiles->SetHighlighted(true);
}

// The profile in the selected row, or -1 for playing without one: when one is picked to be used, that
// is the first row.
int cFEUserProfSelect::GetSelectedProfile() {
    if (mPurpose == FOR_USE)
        return mProfiles->GetRow() - 1;
    return mProfiles->GetRow();
}

// Lists the profiles: the name, the team, its level and the credits, with a sign on those that are
// not saved yet. To use one, the first row stands for playing without a profile.
void cFEUserProfSelect::ShowProfiles() {
    unsigned short label[9];
    char text[16];
    int firstRow = 0;
    int count = lbl_8061930C->GetStoredRowCount();
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseLocaleResources* locale = lbl_8061977C;
    if (mPurpose == FOR_USE)
        count++;
    mProfiles->SetRowCount(count, false);
    mProfiles->Init();
    if (mPurpose == FOR_USE) {
        firstRow = 1;
        mProfiles->SetCellText(0, 0, locale->GetText(16309), FEELEMENT_TEXT_BUTTON);
        for (int column = 1; column < mProfiles->GetColumnCount(); column++)
            mProfiles->SetCellText(0, column, locale->GetText(3004), FEELEMENT_TEXT_BUTTON);
    }
    for (int row = firstRow, profile = 0; row < count; row++, profile++) {
        database->CopyRowLabel(profile, label, 0);
        mProfiles->SetCellText(row, 0, label, FEELEMENT_TEXT_BUTTON);
        unsigned int team = database->GetRowWord(profile, 0);
        mProfiles->SetCellText(row, 1, locale->GetText(GetTeamName1IdByKey(team)),
                               FEELEMENT_TEXT_BUTTON);
        int level = GetLeagueLevel(database->ReadLookupIntByKey(TEAM_LEAGUE, team));
        mProfiles->SetCellText(row, 2, locale->GetText(GetLevelText(level)), FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", database->GetRowColumn(profile, PROFILE_CREDITS));
        mProfiles->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
        if (database->IsStoredRowDirty(profile))
            mProfiles->GetCell(row, 0)->AsGroup()->Get("PROFDIRTY", true)->AsShape()->SetVisible(true);
        else
            mProfiles->GetCell(row, 0)->AsGroup()->Get("PROFDIRTY", true)->AsShape()->SetVisible(false);
    }
}

// Shows the profile that is now selected.
void cFEUserProfSelect::OnGridMove(cFEGridGroup* grid) {
    if (grid == mProfiles)
        ShowProfile(GetSelectedProfile(), mInfo);
}

// Moves up in the list of profiles.
bool cFEUserProfSelect::OnUp(int pad) {
    mProfiles->OnUp();
    return true;
}

// Up was let go: the list of profiles stops scrolling.
bool cFEUserProfSelect::OnUpReleased(int pad) {
    mProfiles->OnUpReleased();
    return true;
}

// Moves down in the list of profiles.
bool cFEUserProfSelect::OnDown(int pad) {
    mProfiles->OnDown();
    return true;
}

// Down was let go: the list of profiles stops scrolling.
bool cFEUserProfSelect::OnDownReleased(int pad) {
    mProfiles->OnDownReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfSelect::OnPointer(cFEElement* element, int cell, int row, int column) {
    return false;
}

// Goes on with the selected profile: to change it, to save it or to use it. The other command goes
// back.
void cFEUserProfSelect::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_ACCEPT: {
        cFEScreenName name;
        if (mPurpose == FOR_EDIT) {
            name = "EDIT";
            cFEScreenData* data = &cFESettings::Get()->mData;
            data->mUnk610 = GetSelectedProfile();
        } else if (mPurpose == FOR_SAVE) {
            name = "SAVE";
            PrepareProfileSave(GetSelectedProfile());
        } else {
            name = "SETACTIVE";
            UseProfile(GetSelectedProfile(), pad);
        }
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}
