#include "common/frontend/screens/femvprewards.h"

#include <stdio.h>

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

// Starts with nothing looked up or chosen.
cFEMvpRewards::cFEMvpRewards(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mCell = 0;
}

// Shows whose profile it is, how many points it has, and how many rewards of each kind are open.
// Those counts stay hidden until their column is selected.
void cFEMvpRewards::OnEnter() {
    char text[400];
    unsigned short name[9];
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = gDatabase;
    int profile = database->GetSelectedStoredRow();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    navBar->AddAccept();
    mUser = Get("USER", true)->AsGroup();
    mCell = Get("CELL", true)->AsGridGroup();
    database->CopyRowLabel(profile, name, 9);
    mUser->Get("USERNAME", true)->AsText()->SetText(name);
    sprintf(text, "%d", database->GetRowColumn(profile, PROFILE_CREDITS));
    mUser->Get("CREDITS", true)->AsText()->SetText(text);
    sprintf(text, "%d / %d", database->CountRowTailFlags(profile), NUM_ALL_STAR_TEAMS);
    cFEGroup* tile = mCell->GetCell(0, REWARD_COLUMN_TEAMS)->Get("UNLOCKED", true)->AsGroup();
    tile->Get("TX1", true)->AsText()->SetText(text);
    tile->SetVisible(false);
    sprintf(text, "%d / %d", database->CountRowExtendedFlags(profile), NUM_LEGENDS);
    tile = mCell->GetCell(0, REWARD_COLUMN_PLAYERS)->Get("UNLOCKED", true)->AsGroup();
    tile->Get("TX1", true)->AsText()->SetText(text);
    tile->SetVisible(false);
    sprintf(text, "%d / %d", database->CountRowPrimaryFlags(profile), NUM_UNLOCKABLE_JERSEYS);
    tile = mCell->GetCell(0, REWARD_COLUMN_JERSEYS)->Get("UNLOCKED", true)->AsGroup();
    tile->Get("TX1", true)->AsText()->SetText(text);
    tile->SetVisible(false);
    sprintf(text, "%d / %d", database->CountRowSecondaryFlags(profile), NUM_UNLOCKABLE_STADIUMS);
    tile = mCell->GetCell(0, REWARD_COLUMN_STADIUMS)->Get("UNLOCKED", true)->AsGroup();
    tile->Get("TX1", true)->AsText()->SetText(text);
    tile->SetVisible(false);
    mCell->SetColumn(REWARD_COLUMN_CREDITS);
    mCell->SetHighlighted(true);
}

// Opens the screen of the selected column.
bool cFEMvpRewards::OnAccept(int pad) {
    cFEScreenName name;
    switch (mCell->GetColumn()) {
    case REWARD_COLUMN_CREDITS:
        name = "CREDITS";
        break;
    case REWARD_COLUMN_TEAMS:
        name = "TEAMS";
        break;
    case REWARD_COLUMN_PLAYERS:
        name = "PLAYERS";
        break;
    case REWARD_COLUMN_JERSEYS:
        name = "JERSEYS";
        break;
    case REWARD_COLUMN_STADIUMS:
        name = "STADIUMS";
        break;
    default:
        return false;
    }
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Leaves the screen.
bool cFEMvpRewards::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// The list runs from left to right: up moves left in it.
bool cFEMvpRewards::OnUp(int pad) {
    mCell->OnLeft();
    return true;
}

// Up was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnUpReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves left in the list of rewards.
bool cFEMvpRewards::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// The list runs from left to right: down moves right in it.
bool cFEMvpRewards::OnDown(int pad) {
    mCell->OnRight();
    return true;
}

// Down was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnDownReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// Moves right in the list of rewards.
bool cFEMvpRewards::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of rewards stops scrolling.
bool cFEMvpRewards::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// The pointer works like the accept button.
bool cFEMvpRewards::OnPointer(cFEElement* element, int row, int column, int value) {
    OnAccept(GetId());
    return true;
}

// Shows the mark for an open reward only on the column that is selected.
void cFEMvpRewards::OnEndFrame() {
    int column = mCell->GetColumn();
    if (mColumn != column) {
        mColumn = column;
        for (int i = REWARD_COLUMN_TEAMS; i < NUM_REWARD_COLUMNS; i++)
            mCell->GetCell(0, i)->Get("UNLOCKED", true)->SetVisible(i == mColumn);
    }
}
