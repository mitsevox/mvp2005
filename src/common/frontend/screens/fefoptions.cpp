#include "common/frontend/screens/fefoptions.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include <string.h>

extern "C" {
// The week of spring training that a day falls in, from 0 to 3, or -1 before it.
int fn_8056681C(cSeasonSchedule* schedule, int day);
// Divides an organization's players among its clubs for a week of spring training.
void fn_80560B44(unsigned int organization, int week, int unk);
}

// Starts with nothing looked up or chosen.
cFEFOptions::cFEFOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// The screen serves as two menus. The transactions menu turns off what is not allowed at this time
// of the year; the rosters menu has a version of its own for spring training and turns off what the
// mode does not have.
void cFEFOptions::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    cFEText* text = cFEManager::Get()->GetScreen("TITLETEXT")->Get("TITLE", true)->AsText();
    if (cFESettings::Get()->mStamp == FE_STAMP_TRANSACTIONS) {
        mCell = GetPath("TRANSACTIONS/TRANSACTGRID")->AsGridGroup();
        Get("ROSTERS", true)->SetVisible(false);
        Get("SPRINGROSTERS", true)->SetVisible(false);
        Get("TRANSACTIONS", true)->SetVisible(true);
        text->SetTextId(4520);
        if (lbl_8061930C->GetSavedGameOptions()->mTradeDeadline == 1 && cSeason::Get()->IsTradeDeadlineOver()) {
            mCell->SetCellEnabled(0, 0, false);
            mCell->SetCellEnabled(1, 0, false);
            mCell->SetCellEnabled(2, 0, false);
            mCell->SetRow(3);
        }
    } else {
        if (cSeason::Get()->IsSpringTraining()) {
            mCell = GetPath("SPRINGROSTERS/ROSTERSGRID")->AsGridGroup();
            Get("ROSTERS", true)->SetVisible(false);
            Get("SPRINGROSTERS", true)->SetVisible(true);
        } else {
            mCell = GetPath("ROSTERS/ROSTERSGRID")->AsGridGroup();
            Get("ROSTERS", true)->SetVisible(true);
            Get("SPRINGROSTERS", true)->SetVisible(false);
        }
        Get("TRANSACTIONS", true)->SetVisible(false);
        text->SetTextId(624);
        if (!AreRosterMovesAllowed()) {
            mCell->SetCellEnabled(6, 0, false);
            mCell->SetCellEnabled(4, 0, false);
        }
    }
    PlaceTitle(
        text, cFEManager::Get()->GetScreen("TITLETEXT")->GetType(FEELEMENT_SHAPE, true)->AsShape());
    mCell->SetVisible(true);
    cFEMoviePlayer::Get()->Play(4, 1);
}

// Leaves the screen the way it was entered.
bool cFEFOptions::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// The two automatic commands ask first; every other row opens its screen.
bool cFEFOptions::OnAccept(int pad) {
    if (!strcmp(mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                "AUTODOROSTERS")) {
        AskAutoRosters();
    } else if (!strcmp(mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                       "AUTOSELECT")) {
        AskAutoSelect();
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// Moves down in the menu.
bool cFEFOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// A pick with the pointer works like the accept button.
bool cFEFOptions::OnPointer(cFEElement* element, int row, int column, int value) {
    OnAccept(0);
    return true;
}

// Every row's button is named after the screen it opens.
void cFEFOptions::GetNextScreen(char* name) {
    strncpy(name, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFOptions::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Asks whether to let the computer set the rosters.
void cFEFOptions::AskAutoRosters() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnAutoRostersAnswer, 0, 19879, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskAutoRosters: with yes the computer sets the rosters of the user's organization.
void cFEFOptions::OnAutoRostersAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        lbl_8061930C->SetPayloadHighFlag(lbl_8061930C->GetLabelRowWord(0), 0);
        FixRosters(lbl_8061930C->GetLabelRowWord(0));
    }
}

// Asks whether to let the computer choose the line-ups.
void cFEFOptions::AskAutoSelect() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnAutoSelectAnswer, 0, 23101, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskAutoSelect: with yes the computer divides the players of the user's
// organization among its clubs for the week of spring training, as it does for the others.
void cFEFOptions::OnAutoSelectAnswer(int choice, cFEMenuScreen* owner) {
    cSeason* season = cSeason::Get();
    if (choice == 1) {
        cDatabaseTableManager* tables = lbl_8061930C;
        tables->SetPayloadHighFlag(tables->GetLabelRowWord(0), true);
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        int day = lbl_8061930C->GetCurrentDay();
        int week = fn_8056681C(season->mData.mSchedule, day);
        fn_80560B44(organization, week, 1);
    }
}
