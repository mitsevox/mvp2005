#include "common/frontend/screens/fefoffseasonmenu.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaseemail.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feautocomplete.h"
#include "realcore/realstd/ustr.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFOffSeasonMenu::cFEFOffSeasonMenu(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mAutoComplete = 0;
}

// Shows the rows of the kind of franchise: an owner has one more. When a step was just finished,
// the menu moves on to the next.
void cFEFOffSeasonMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
    cFESettings::Get()->mData.SetUnk600(0);
    if (cFESettings::Get()->IsOwner()) {
        mCell = Get("OWNER", true)->AsGridGroup();
        Get("DYNASTY", true)->SetVisible(false);
    } else {
        mCell = Get("DYNASTY", true)->AsGridGroup();
        Get("OWNER", true)->SetVisible(false);
    }
    mCell->SetVisible(true);
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    mAutoComplete = (cFEAutoComplete*)cFEManager::Get()->GetScreen("AUTOCOMPLETE");
    if (cFESettings::Get()->mStamp == FE_STAMP_OFFSEASON_ACTION_COMPLETED) {
        cFEScreenData& data = cFESettings::Get()->mData;
        ++data.mOffseasonStep;
    }
    mCell->SetHighlightsRow(true);
    ShowSteps();
    ShowRequirements();
}

// Ticks off the steps that are done and selects the one that comes next.
void cFEFOffSeasonMenu::ShowSteps() {
    int step = cFESettings::Get()->mData.mOffseasonStep;
    int row;
    for (row = 0; row < step; ++row) {
        mCell->SetCellEnabled(row, 0, false);
        mCell->SetCellEnabled(row, 1, false);
        mCell->GetCell(row, 0)->Get("DONE", true)->SetVisible(true);
    }
    mCell->SetSelection(row, 0);
}

// Has nothing of its own to do each frame.
void cFEFOffSeasonMenu::Update() {
    cFEMenuScreen::Update();
}

// Moves up in the menu.
bool cFEFOffSeasonMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOffSeasonMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFOffSeasonMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOffSeasonMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Runs the command of the selected row.
bool cFEFOffSeasonMenu::OnAccept(int pad) {
    cFESettings::Get()->mData.mUnk638 = 0;
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFOffSeasonMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

// Every row's button is named after the screen it opens.
void cFEFOffSeasonMenu::GetNextScreen(char* name) {
    name[0] = 0;
    strncpy(name, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// Simulates the off-season up to the selected step.
void cFEFOffSeasonMenu::Simulate() {
    int stop = SEASON_STOP_NONE;
    int row = mCell->GetRow();
    cFESettings::Get()->mData.mOffseasonStep = row;
    if (cFESettings::Get()->IsOwner()) {
        switch (row) {
        case 1:
            stop = SEASON_STOP_RETIREMENTS;
            break;
        case 2:
            stop = SEASON_STOP_DRAFT;
            break;
        case 3:
            stop = SEASON_STOP_USER_PICK;
            break;
        case 4:
            stop = SEASON_STOP_DRAFT_DONE;
            break;
        case 5:
            stop = SEASON_STOP_CONTRACTS;
            break;
        case 6:
            stop = SEASON_STOP_FREE_AGENTS;
            break;
        case 7:
            stop = SEASON_STOP_STAFF;
            break;
        }
    } else {
        switch (row) {
        case 1:
            stop = SEASON_STOP_RETIREMENTS;
            break;
        case 2:
            stop = SEASON_STOP_DRAFT;
            break;
        case 3:
            stop = SEASON_STOP_USER_PICK;
            break;
        case 4:
            stop = SEASON_STOP_DRAFT_DONE;
            break;
        case 5:
            stop = SEASON_STOP_CONTRACTS;
            break;
        case 6:
            stop = SEASON_STOP_FREE_AGENTS;
            break;
        }
    }
    mAutoComplete->Start(stop, this, OnFinished);
}

// Opens the next screen. With spring training ahead, a user who is new in the organization gets its
// goals by email first.
void cFEFOffSeasonMenu::GoOn() {
    if (cSeason::Get()->mStop == SEASON_STOP_SPRING_TRAINING) {
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        if (!lbl_8061930C->ReadPayloadValueByKey(ORG_NUMYEARSIN, organization)) {
            unsigned int team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
            unsigned int strength = lbl_8061930C->ReadLookupIntByKey(TEAM_STRENGTH_TIER, team);
            lbl_8061930C->GetEmailInbox()->SendGoals(team, strength);
        }
    }
    cFEManager::Get()->GoToNextScreen(this);
}

// AUTOCOMPLETE has finished its job: goes on to the next screen.
void cFEFOffSeasonMenu::OnFinished(cFEMenuScreen* screen) {
    ((cFEFOffSeasonMenu*)screen)->GoOn();
}

// The answer to the question whether to simulate on.
void cFEFOffSeasonMenu::OnSimulateAnswer(int choice, cFEMenuScreen* owner) {
    cFEFOffSeasonMenu* screen = (cFEFOffSeasonMenu*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        screen->Simulate();
        break;
    }
}

// The answer to the question of the last row, which leaves the off-season: with yes the season of
// the franchise ends and the next screen opens.
void cFEFOffSeasonMenu::OnQuitAnswer(int choice, cFEMenuScreen* owner) {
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

// Whether the selected row is further on than the step that comes next.
bool cFEFOffSeasonMenu::SkipsSteps() {
    int row = mCell->GetRow();
    return row > cFESettings::Get()->mData.mOffseasonStep;
}

// Runs the command of a row. The last row ends the season, and one that skips steps simulates them;
// both ask first.
void cFEFOffSeasonMenu::OnNavBar(int command, int pad) {
    if ((cFESettings::Get()->IsDynasty() && command == 7) ||
        (cFESettings::Get()->IsOwner() && command == 8)) {
        int textId = 29;
        if (cFESettings::Get()->IsDynasty())
            textId = 20410;
        else if (cFESettings::Get()->IsOwner())
            textId = 22336;
        mPopup->Set(this, OnQuitAnswer, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
        mPopup->Open();
    } else if (SkipsSteps()) {
        unsigned short text[700];
        DatabaseLocaleResources* locale = lbl_8061977C;
        if ((cFESettings::Get()->IsDynasty() && command == 6) ||
            (cFESettings::Get()->IsOwner() && command == 7)) {
            USTR_strcpy(text, locale->GetText(20412));
        } else {
            cFETextButton* button =
                mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton();
            const unsigned short* question = locale->GetText(6417);
            USTR_substitute(text, question, button->GetText());
        }
        const unsigned short* yes = locale->GetText(1001);
        mPopup->Set(this, OnSimulateAnswer, 0, text, 2, -1, 1, yes, locale->GetText(1000), 0, 0, 0,
                    false);
        mPopup->Open();
    } else {
        GoOn();
    }
}

// Shows what the roster still needs once the fifth step is done, whose row can then not be picked.
void cFEFOffSeasonMenu::ShowRequirements() {
    bool isBlocked = mCell->IsCellEnabled(4, 0) == false;
    cFEGroup* info = Get("REQINFO", true)->AsGroup();
    if (isBlocked) {
        ShowRosterRequirements(lbl_8061930C->GetLabelRowWord(0), info);
        info->SetVisible(true);
    } else {
        info->SetVisible(false);
    }
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFOffSeasonMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}
