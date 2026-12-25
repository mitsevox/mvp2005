#include "common/frontend/screens/feplayergridscreen.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/synctask.h"
#include "common/audio/audio.h"

// The columns of the club and of its level.
const int kClubColumn = 5;
const int kLevelColumn = 6;

// Starts without players, sorted by the names.
cFEPlayerGridScreen::cFEPlayerGridScreen(const char* name, bool visible, bool enabled, int x, int y,
                                         int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mGrid(0), mNavBar(0),
      mPlayerInfoBar(0), mCount(0), mSortColumn(4), mDescending(false) {}

// Takes the table and the two bars, and empties the list.
void cFEPlayerGridScreen::Init() {
    cFEMenuScreen::Init();
    mGrid = Get("PLAYERGRID", true)->AsGridGroup();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    for (int i = 0; i < MAX_PLAYERS; ++i)
        mPlayers[i] = 0;
}

// Sets the bar with the details up without a player.
void cFEPlayerGridScreen::OnEnter() {
    cFEMenuScreen::OnEnter();
    bool isFranchise = cFESettings::Get()->IsFranchise();
    mNavBar->Attach(this);
    mNavBar->AddBack(PLAYER_GRID_BACK);
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, false,
                                !isFranchise);
    // The bar has no page with this title, so it stays where it is.
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9043);
    mGrid->SetHighlightsRow(true);
}

// The database's key of the player in the selected row.
unsigned int cFEPlayerGridScreen::GetSelectedPlayer() {
    return mPlayers[mGrid->GetRow()];
}

// Shows the players with their club and its level, and says so when the list is too long.
void cFEPlayerGridScreen::ShowList(cPickList<int>* players) {
    int positions[MAX_PLAYERS];
    unsigned short text[100];
    cDatabaseTableManager* database = lbl_8061930C;
    int count = MAX_PLAYERS;
    unsigned int player;
    players->First();
    mCount = 0;
    if ((int)players->GetCount() < MAX_PLAYERS)
        count = players->GetCount();
    int read = 0;
    while (read < count) {
        ++read;
        player = players->Get();
        mPlayers[mCount] = player;
        positions[mCount] = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        ++mCount;
        players->Step();
    }

    int column = mGrid->GetColumn();
    mGrid->SetRowCount(mCount, false);
    mGrid->SetTextCapacity(30);
    mGrid->Init();
    mGrid->SetColumn(column);
    if (mCount > 0) {
        ShowPlayerRows(mPlayers, positions, mCount, 0, mGrid, 0, 1, 0, 0, 0);
        for (int row = 0; row < mCount; ++row) {
            player = mPlayers[row];
            mGrid->SetCellVisible(row, 0, false);
            unsigned int team = database->GetPlayerTeam(player);
            if (team == 0) {
                mGrid->SetCellText(row, kClubColumn, lbl_8061977C->GetText(6731),
                                   FEELEMENT_TEXT_BUTTON);
                mGrid->SetCellText(row, kLevelColumn, lbl_8061977C->GetText(6731),
                                   FEELEMENT_TEXT_BUTTON);
            } else {
                mGrid->SetCellText(row, kClubColumn,
                                   lbl_8061977C->GetText(GetTeamName1IdByKey(team)),
                                   FEELEMENT_TEXT_BUTTON);
                int level = GetLeagueLevel(database->ReadLookupIntByKey(TEAM_LEAGUE, team));
                mGrid->SetCellText(row, kLevelColumn, lbl_8061977C->GetText(GetLevelText(level)),
                                   FEELEMENT_TEXT_BUTTON);
            }
            SYNCTASK_run(0);
        }
        mGrid->SetHighlighted(true);
        mGrid->SetVisible(true);
        mGrid->SortRows(mSortColumn, !mDescending, (int*)mPlayers);
        mNavBar->Add(3, 6703, PLAYER_GRID_INFO);
        mNavBar->Add(2, 8218, PLAYER_GRID_SORT);
        mNavBar->Add(0, 14510, PLAYER_GRID_EDIT);
    } else {
        mGrid->SetVisible(false);
        mNavBar->Remove(2);
        mNavBar->Remove(3);
        mNavBar->Remove(0);
    }
    OnPlayerSelected();

    if (count < (int)players->GetCount()) {
        USTR_sprintf(text, lbl_8061977C->GetText(20048), count);
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->Set(this, cFEPopup::IgnoreAnswer, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0,
                   0, 0, 0, false);
        popup->Open();
    }
}

// Has nothing for the pointer.
bool cFEPlayerGridScreen::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}

// Goes to the player below.
bool cFEPlayerGridScreen::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Stops going down.
bool cFEPlayerGridScreen::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Goes to the player above.
bool cFEPlayerGridScreen::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Stops going up.
bool cFEPlayerGridScreen::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}

// Goes to the column on the left, unless the bar with the details turns its pages.
bool cFEPlayerGridScreen::OnLeft(int pad) {
    if (!mPlayerInfoBar->IsVisible())
        mGrid->OnLeft();
    return true;
}

// Stops going left.
bool cFEPlayerGridScreen::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->IsVisible())
        mGrid->OnLeftReleased();
    return true;
}

// Goes to the column on the right, unless the bar with the details turns its pages.
bool cFEPlayerGridScreen::OnRight(int pad) {
    if (!mPlayerInfoBar->IsVisible())
        mGrid->OnRight();
    return true;
}

// Stops going right.
bool cFEPlayerGridScreen::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->IsVisible())
        mGrid->OnRightReleased();
    return true;
}

// Asks to wait for a frame while the editor opens.
void cFEPlayerGridScreen::StartAdvance() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetWait(this, 0, OnWaitDone, OnWaitOver, 14945, -1, 0.0f, 1);
    popup->SetOpenSound(0);
    popup->Open();
}

// Closes the box without a sound.
void cFEPlayerGridScreen::OnWaitOver(cFEMenuScreen* owner) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetCloseSound(0);
    popup->EndWait();
}

// Opens the editor.
void cFEPlayerGridScreen::OnWaitDone(cFEMenuScreen* owner) {
    cFEScreenName name;
    name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// Shows the details of the player that is selected now.
void cFEPlayerGridScreen::OnGridMove(cFEGridGroup* grid) {
    if (grid == mGrid && mPlayerInfoBar->GetPlayer2() != 0)
        mPlayerInfoBar->SetPlayer2(GetSelectedPlayer());
    OnPlayerSelected();
}

// Leaves, opens the editor, opens or closes the bar with the details, or sorts the table by the
// selected column. Sorting by the same column again turns the order around.
void cFEPlayerGridScreen::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case PLAYER_GRID_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case PLAYER_GRID_EDIT:
        StartAdvance();
        break;
    case PLAYER_GRID_INFO:
        if (mPlayerInfoBar->GetSelectedSide() != cFEPlayerInfoBar::SIDE_NONE) {
            mNavBar->Add(3, 6703, PLAYER_GRID_INFO);
            mNavBar->Add(2, 8218, PLAYER_GRID_SORT);
            mPlayerInfoBar->SetPlayer2(0);
            mPlayerInfoBar->SelectSide(2, false);
            FrontendAudio::Get()->Play(163);
            OnInfoClosed();
        } else {
            int count = mGrid->GetRowCount();
            if (count > 0) {
                mNavBar->Add(3, 14242, PLAYER_GRID_INFO);
                mNavBar->Remove(2);
                mPlayerInfoBar->SetPlayer2(GetSelectedPlayer());
                mPlayerInfoBar->SelectSide(1, false);
                mPlayerInfoBar->ShowArrows(1, count > 1);
                FrontendAudio::Get()->Play(163);
                OnInfoOpened();
            }
        }
        break;
    case PLAYER_GRID_SORT: {
        FrontendAudio::Get()->Play(163);
        int column = mGrid->GetColumn();
        if (column != mSortColumn) {
            mSortColumn = column;
            mDescending = false;
        }
        mGrid->SortRows(column, mDescending, (int*)mPlayers);
        mDescending = !mDescending;
        OnPlayerSelected();
        break;
    }
    }
}
