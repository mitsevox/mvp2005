#include "common/frontend/screens/feuserprofiles.h"

#include "common/audio/audio.h"
#include "common/database/databaselocale.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/feframe.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEUserProfiles::cFEUserProfiles(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mActions = 0;
    mSlot = -1;
    mCell = 0;
    mReplace = 0;
}

// Has nothing of its own to give back.
cFEUserProfiles::~cFEUserProfiles() {}

// Finds the lists and puts the choice of the profile to replace over the rest of the screen. After
// profiles were loaded from the memory card, the one that was saved in use is in use again.
void cFEUserProfiles::Init() {
    unsigned short text[400];
    cFEMenuScreen::Init();
    mActions = Get("ACTIONS", true)->AsGridGroup();
    mReplace = Get("REPLACE", true)->AsGroup();
    mCell = mReplace->Get("CELL", true)->AsGridGroup();
    mCell->SetEnabled(false);
    mReplace->SetVisible(false);
    int layer = mReplace->mLayer + 3;
    mReplace->SetLayer(layer);
    mCell->SetLayer(layer);
    mReplace->Get("MSG", true)->SetLayer(layer);
    mReplace->Get("FRAME", true)->SetLayer(layer);
    USTR_sprintf(text, gLocale->GetText(16333), MAX_PROFILES);
    mReplace->Get("MSG", true)->AsText()->SetText(text);
    cFEScreenData* data = &cFESettings::Get()->mData;
    if (data->mReturnsToProfiles) {
        int pad = data->mProfilesPad;
        data->mReturnsToProfiles = 0;
        if (data->mUnk4F0)
            UseProfile(gDatabase->GetSelectedStoredRow(), pad);
    }
}

// Offers the buttons of the screen and shows the profile that is in use: its details, its team's
// colours and whether it still has to be saved.
void cFEUserProfiles::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->Add(0, 16, COMMAND_ACCEPT);
    int profile = gDatabase->GetSelectedStoredRow();
    ShowProfile(profile, Get("INFO", true)->AsGroup());
    mActions->SetSelection(0, 0);
    mActions->SetHighlighted(true);
    if (profile != -1) {
        unsigned int team = gDatabase->GetRowWord(profile, 0);
        mGradient = Get("TEAMGRADS", true)->AsGroup()->Get("GRADIENT", true)->AsShapeList();
        mGradient->SelectTeam(team, false);
        Get("TEAMGRADS", true)->SetVisible(true);
    } else {
        Get("TEAMGRADS", true)->SetVisible(false);
    }
    if (gDatabase->GetSelectedStoredRow() != -1 && gDatabase->IsStoredRowDirty(profile)) {
        Get("PROFDIRTYTEXT", true)->SetVisible(true);
        Get("PROFDIRTY", true)->SetVisible(true);
    } else {
        Get("PROFDIRTYTEXT", true)->SetVisible(false);
        Get("PROFDIRTY", true)->SetVisible(false);
    }
}

// Has nothing of its own to do each frame.
void cFEUserProfiles::Update() {
    cFEMenuScreen::Update();
}

// Picks the place for a new profile, or runs the selected command. The last row of the list gives
// up.
bool cFEUserProfiles::OnAccept(int pad) {
    if (mCell->mEnabled) {
        if (mCell->GetRow() == mCell->GetRowCount() - 1)
            CloseReplace(false);
        else
            CloseReplace(true);
    } else {
        OnNavBar(COMMAND_ACCEPT, 0);
    }
    return true;
}

// Moves up in the list of profiles while that is open, else in the menu.
bool cFEUserProfiles::OnUp(int pad) {
    if (mCell->mEnabled)
        mCell->OnUp();
    else
        mActions->OnUp();
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFEUserProfiles::OnUpReleased(int pad) {
    if (mCell->mEnabled)
        mCell->OnUpReleased();
    else
        mActions->OnUpReleased();
    return true;
}

// Moves down in the list of profiles while that is open, else in the menu.
bool cFEUserProfiles::OnDown(int pad) {
    if (mCell->mEnabled)
        mCell->OnDown();
    else
        mActions->OnDown();
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFEUserProfiles::OnDownReleased(int pad) {
    if (mCell->mEnabled)
        mCell->OnDownReleased();
    else
        mActions->OnDownReleased();
    return true;
}

// Moves left in the menu.
bool cFEUserProfiles::OnLeft(int pad) {
    mActions->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEUserProfiles::OnLeftReleased(int pad) {
    mActions->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEUserProfiles::OnRight(int pad) {
    mActions->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEUserProfiles::OnRightReleased(int pad) {
    mActions->OnRightReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfiles::OnPointer(cFEElement* element, int cell, int row, int column) {
    return false;
}

// All places for profiles are taken: opens the list of the profiles to replace.
void cFEUserProfiles::OpenReplace() {
    unsigned short label[9];
    mReplace->SetEnabled(true);
    mReplace->SetVisible(true);
    mActions->SetEnabled(false);
    FrontendAudio::Get()->Play(157);
    cFEManager::Get()->FindScreen("NAVBAR")->SetEnabled(false);
    cDatabaseTableManager* database = gDatabase;
    for (unsigned int i = 0; i < database->GetStoredRowCount(); i++) {
        database->CopyRowLabel(i, label, 0);
        mCell->SetCellText(i, 0, label, FEELEMENT_TEXT_BUTTON);
    }
    mCell->SetSelection(0, 0);
}

// Puts away the list of profiles to replace and goes on with the one that was picked, if any.
void cFEUserProfiles::CloseReplace(bool picked) {
    mReplace->SetEnabled(false);
    mReplace->SetVisible(false);
    mActions->SetEnabled(true);
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->SetEnabled(true);
    if (picked) {
        mSlot = mCell->GetRow();
        OnNavBar(COMMAND_ACCEPT, 0);
    } else {
        FrontendAudio::Get()->Play(157);
        mSlot = -1;
    }
}

// Runs the selected command, whose name is that of the next screen too, or goes back. A new
// profile needs a free place, so one to replace is picked first when there is none.
void cFEUserProfiles::OnNavBar(int command, int pad) {
    unsigned int isReplacing = mReplace->mVisible;
    if (isReplacing)
        return;
    switch (command) {
    case COMMAND_ACCEPT: {
        const char* action = mActions->GetSelectedCell()->GetType(FEELEMENT_FRAME, true)->AsFrame()->mName;
        if (!strcmp("CREATE", action) || !strcmp("LOAD", action)) {
            if (gDatabase->GetStoredRowCount() == MAX_PROFILES && mSlot == -1) {
                OpenReplace();
                break;
            }
            int slot = mSlot;
            if (slot != -1)
                gDatabase->SetStoredReplacementRow(slot);
        }
        if (strcmp("SAVE", action)) {
            if (!strcmp("LOAD", action)) {
                cFESettings::Get()->mData.SetReturnsToProfiles(1, pad);
                cFEScreenData* data = &cFESettings::Get()->mData;
                data->SetCardAccess(cFECardAccess::ACTION_LOAD, SECTION_PROFILE_HEADERS, 0,
                                gLocale->GetText(1549));
            } else if (!strcmp("DELETE", action)) {
                cFEScreenData* data = &cFESettings::Get()->mData;
                data->SetCardAccess(cFECardAccess::ACTION_DELETE, SECTION_PROFILE_HEADERS, 0,
                                gLocale->GetText(1549));
            }
        }
        cFEScreenName name;
        name = action;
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
