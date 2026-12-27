#include "common/frontend/screens/fetrophyroom.h"

#include <stdio.h>

#include "common/database/awards.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/databaselocale.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

// By honor: the name of the trophy, which nothing reads, the text that describes it, and the number of
// its picture.
const int cFETrophyRoom::sNames[NUM_HONOR_ENTRIES] = {
    17050, 17051, 17052, 17053, 17054, 17055, 17056, 17057, 17058, 17059, 17061
};
const int cFETrophyRoom::sTexts[NUM_HONOR_ENTRIES] = {
    17062, 17063, 17064, 17065, 17066, 17067, 17068, 17069, 17070, 17071, 17073
};
const int cFETrophyRoom::sPictures[NUM_HONOR_ENTRIES] = {
    0, 1, 11, 3, 5, 7, 1, 9, 10, 8, 6
};

// Starts with nothing looked up or chosen.
cFETrophyRoom::cFETrophyRoom(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mTrophySpin = 0;
    mTrophyList = 0;
    mDescription = 0;
    mTrophyShape = 0;
    mHistory = 0;
    mTotal = 0;
}

// Makes room for nine pictures and finds the elements that show a trophy and its history.
void cFETrophyRoom::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mUser = Get("USER", true)->AsGroup();
    mTrophySpin = Get("SPIN", true)->AsSpinGroup();
    mTrophyList = mTrophySpin->Get("TROPHY", true)->AsTextList();
    mDescription = Get("DESCRIPTION", true)->AsText();
    mTrophyShape = Get("TROPHY", true)->AsShape();
    mHistory = Get("HISTORY", true)->AsGroup();
    mTotal = Get("TOTAL", true)->AsGroup();
}

// Shows whose trophies they are and lists the trophies. There is none for a division series.
void cFETrophyRoom::OnEnter() {
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = gDatabase;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    mProfile = database->GetSelectedStoredRow();
    unsigned short name[9];
    database->CopyRowLabel(mProfile, name, 9);
    mUser->Get("USERNAME", true)->AsText()->SetText(name);
    mTrophyList->Clear();
    mTrophyList->Add(17050, HONOR_ENTRY_WORLD_SERIES);
    mTrophyList->Add(17051, HONOR_ENTRY_WORLD_SERIES_MVP);
    mTrophyList->Add(17052, HONOR_ENTRY_LEAGUE_SERIES);
    mTrophyList->Add(17053, HONOR_ENTRY_MVP);
    mTrophyList->Add(17054, HONOR_ENTRY_CY_YOUNG);
    mTrophyList->Add(17055, HONOR_ENTRY_ROOKIE);
    mTrophyList->Add(17056, HONOR_ENTRY_DIVISION_SERIES);
    mTrophyList->Add(17057, HONOR_ENTRY_RELIEVER);
    mTrophyList->Add(17058, HONOR_ENTRY_SILVER_SLUGGER);
    mTrophyList->Add(17059, HONOR_ENTRY_GOLD_GLOVE);
    mTrophyList->Add(17061, HONOR_ENTRY_ALL_STAR_MVP);
    mTrophyList->RemoveValue(HONOR_ENTRY_DIVISION_SERIES);
    mShownTrophy = HONOR_ENTRY_WORLD_SERIES;
    mTrophyList->SelectValue(HONOR_ENTRY_WORLD_SERIES);
    ShowTrophy();
}

// Stops loading the pictures and leaves the screen.
bool cFETrophyRoom::OnBack(int pad) {
    cOnDemandManager::Get()->CancelLoads();
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Left turns back the trophy.
bool cFETrophyRoom::OnLeft(int pad) {
    mTrophySpin->OnPrevious(true);
    return true;
}

// Left was let go: stops turning back the trophy.
bool cFETrophyRoom::OnLeftReleased(int pad) {
    mTrophySpin->OnPreviousReleased();
    return true;
}

// Right turns on the trophy.
bool cFETrophyRoom::OnRight(int pad) {
    mTrophySpin->OnNext(true);
    return true;
}

// Right was let go: stops turning on the trophy.
bool cFETrophyRoom::OnRightReleased(int pad) {
    mTrophySpin->OnNextReleased();
    return true;
}

// Another trophy was chosen: shows it.
void cFETrophyRoom::OnSpin(cFESpinGroup* spin, bool next) {
    mShownTrophy = mTrophyList->GetValue();
    ShowTrophy();
}

// Shows the picture of the trophy, what it is for and how often the user won it. Titles of the club
// are listed with the year and the club, awards of its players with the year, the player, his
// position and the league, as many as the profile keeps. Of the others only the number is known.
void cFETrophyRoom::ShowTrophy() {
    char text[50];
    unsigned short title[50];
    unsigned short name[18];
    cFEGridGroup* grid;
    cDatabaseTableManager* database = gDatabase;
    cOnDemandManager::Get()->LoadAward(mTrophyShape, sPictures[mShownTrophy]);
    mDescription->SetText(gLocale->GetText(sTexts[mShownTrophy]));
    unsigned int type = database->GetRowSectionType(mProfile, mShownTrophy);
    unsigned int count = database->GetRowSectionCount(mProfile, mShownTrophy);
    unsigned int places = database->GetRowSectionCapacity(mProfile, mShownTrophy);
    switch (type) {
    case HONOR_ENTRY_TYPE_TOTAL:
        mTotal->SetVisible(true);
        mHistory->SetVisible(false);
        sprintf(text, "%d", count);
        mTotal->Get("TOTAL", true)->AsText()->SetText(text);
        break;
    case HONOR_ENTRY_TYPE_PLAYER:
        mTotal->SetVisible(false);
        mHistory->SetVisible(true);
        if (places == 1)
            USTR_strcpy(title, gLocale->GetText(17076));
        else
            USTR_sprintf(title, gLocale->GetText(17074), places);
        mHistory->Get("TITLE", true)->AsText()->SetText(title);
        grid = mHistory->Get("GRID", true)->AsGridGroup();
        grid->SetVisibleRowCount(MIN(places, count));
        grid->SetVisibleColumnCount(4);
        if (grid->GetVisibleRowCount() > 0) {
            grid->SetVisible(true);
            grid->Init();
        } else {
            grid->SetVisible(false);
        }
        for (unsigned int i = 0; i < places && i < count; i++) {
            sprintf(text, "%d",
                    database->GetRowSectionEntryField(mProfile, mShownTrophy, i, HONOR_FIELD_YEAR));
            grid->SetCellText(i, 0, text, FEELEMENT_TEXT);
            database->ReadRowSectionEntryText(mProfile, mShownTrophy, i, name, 18);
            grid->SetCellText(i, 1, name, FEELEMENT_TEXT);
            int position =
                database->GetRowSectionEntryField(mProfile, mShownTrophy, i, HONOR_FIELD_POSITION);
            grid->SetCellText(i, 2, GetPositionName(position), FEELEMENT_TEXT);
            int league = database->GetRowSectionEntryField(mProfile, mShownTrophy, i, HONOR_FIELD_LEAGUE);
            grid->SetCellText(i, 3, gLocale->GetText(GetLeagueText(league)),
                              FEELEMENT_TEXT);
        }
        sprintf(text, "%d", count);
        mHistory->Get("TOTAL", true)->AsText()->SetText(text);
        break;
    case HONOR_ENTRY_TYPE_CLUB:
        mTotal->SetVisible(false);
        mHistory->SetVisible(true);
        if (places == 1)
            USTR_strcpy(title, gLocale->GetText(17076));
        else
            USTR_sprintf(title, gLocale->GetText(17074), places);
        mHistory->Get("TITLE", true)->AsText()->SetText(title);
        grid = mHistory->Get("GRID", true)->AsGridGroup();
        grid->SetVisibleRowCount(MIN(places, count));
        grid->SetVisibleColumnCount(2);
        if (grid->GetVisibleRowCount() > 0) {
            grid->SetVisible(true);
            grid->Init();
        } else {
            grid->SetVisible(false);
        }
        for (unsigned int i = 0; i < places && i < count; i++) {
            sprintf(text, "%u",
                    database->GetRowSectionEntryHalfword(mProfile, mShownTrophy, i));
            grid->SetCellText(i, 0, text, FEELEMENT_TEXT);
            unsigned int team = database->GetRowSectionEntryWord(mProfile, mShownTrophy, i);
            grid->SetCellText(i, 1, gLocale->GetText(GetTeamName0IdByKey(team)),
                              FEELEMENT_TEXT);
        }
        sprintf(text, "%d", count);
        mHistory->Get("TOTAL", true)->AsText()->SetText(text);
        break;
    }
}
