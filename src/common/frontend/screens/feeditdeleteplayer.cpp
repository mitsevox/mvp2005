#include "common/frontend/screens/feeditdeleteplayer.h"

#include "common/database/databasetablemanager.h"
#include "common/database/playerlists.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

extern "C" {
// Shows the statistics of a player, and hides them.
void fn_80123858(cFEGroup* panel, unsigned int player, int unk);
void fn_801240C0(cFEGroup* panel);
}

// The button that this screen has beside those of the list.
enum eEditDeletePlayerCommand { EDIT_DELETE_PLAYER_DELETE = PLAYER_GRID_NUM_COMMANDS };

// Starts without the statistics.
cFEEditDeletePlayer::cFEEditDeletePlayer(const char* name, bool visible, bool enabled, int x, int y,
                                         int width, int height, int layer)
    : cFEPlayerGridScreen(name, visible, enabled, x, y, width, height, layer), mStats(0) {}

// Takes the screen with the statistics, too.
void cFEEditDeletePlayer::Init() {
    cFEPlayerGridScreen::Init();
    mStats = cFEManager::Get()->GetScreen("BATPITCHSTATS");
}

// Puts the title up. The player that was edited last is looked up, but the first row is selected
// after that all the same.
void cFEEditDeletePlayer::OnEnter() {
    cFEPlayerGridScreen::OnEnter();
    cFEText* title;
    if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER) {
        title = Get("TITLETEXT", true)->AsText();
        title->SetTextId(9811);
    } else {
        title = Get("TITLETEXT", true)->AsText();
        title->SetTextId(9810);
    }
    PlaceTitle(title, Get("UNDERSCORE", true)->AsShape());
    ShowCreatedPlayers();
    if (mCount > 0) {
        if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
            mGrid->SetSelection(0, 1);
        } else {
            SelectPlayer(cFESettings::Get()->mData.mUnk4F4);
            mGrid->SetSelection(0, 1);
        }
    }
}

// Lists the players that the user has made: all of them to edit, and those without a club to
// delete. Without any the screen says why.
void cFEEditDeletePlayer::ShowCreatedPlayers() {
    cPlayerList<40> players;
    if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER)
        AddCreatedPlayers(&players, 0);
    else
        AddCreatedPlayers(&players, 1);
    ShowList(&players);
    if (mCount > 0) {
        Get("HELP", true)->SetVisible(false);
        Get("NOPLAYERS", true)->SetVisible(false);
        if (cFESettings::Get()->GetStamp() == FE_STAMP_EDITCREATEDPLAYER)
            mNavBar->Add(0, 14510, PLAYER_GRID_EDIT);
        else
            mNavBar->Add(0, 1562, EDIT_DELETE_PLAYER_DELETE);
    } else if (cFESettings::Get()->GetStamp() != FE_STAMP_EDITCREATEDPLAYER) {
        players.Clear();
        AddCreatedPlayers(&players, 0);
        if (players.GetCount() != 0) {
            Get("HELP", true)->SetVisible(true);
            Get("NOPLAYERS", true)->SetVisible(false);
        } else {
            Get("HELP", true)->SetVisible(false);
            Get("NOPLAYERS", true)->SetVisible(true);
        }
    } else {
        Get("HELP", true)->SetVisible(false);
        Get("NOPLAYERS", true)->SetVisible(true);
    }
}

// Asks before it deletes the player, or opens the editor with him.
void cFEEditDeletePlayer::OnNavBar(int command, int pad) {
    switch (command) {
    case EDIT_DELETE_PLAYER_DELETE: {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnDeleteAnswer, MayNotLeave, 14530, 2, -1, 1, 13801, 9951, 0, 0, 0, false);
        popup->Open();
        break;
    }
    case PLAYER_GRID_EDIT: {
        cFEScreenData& data = cFESettings::Get()->mData;
        data.mUnk4F4 = GetSelectedPlayer();
        StartEdit();
        break;
    }
    default:
        cFEPlayerGridScreen::OnNavBar(command, pad);
        break;
    }
}

// Shows the statistics of the player.
void cFEEditDeletePlayer::OnPlayerSelected() {
    if (mGrid->GetRowCount() > 0) {
        unsigned int player = GetSelectedPlayer();
        fn_80123858(mStats, player, 1);
    } else {
        fn_801240C0(mStats);
    }
}

// Deletes the player, which only marks him as hidden, and lists the ones that are left.
void cFEEditDeletePlayer::OnDeleteAnswer(int choice, cFEMenuScreen* owner) {
    cFEEditDeletePlayer* screen = (cFEEditDeletePlayer*)owner;
    cDatabaseTableManager* database = lbl_8061930C;
    if (choice == 0) {
        database->WriteAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, screen->GetSelectedPlayer(), 1);
        if (screen->mPlayerInfoBar->IsVisible())
            screen->OnNavBar(PLAYER_GRID_INFO, 0);
        screen->ShowCreatedPlayers();
        screen->SayDeleted();
    }
}

// Says that the player is gone.
void cFEEditDeletePlayer::SayDeleted() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, IgnoreAnswer, 0, 8173, 1, -1, 1, 9950, 0, 0, 0, 0, false);
    popup->SetOpenSound(0);
    popup->Open();
}

// The table lights up only while the screen is on.
void cFEEditDeletePlayer::SetEnabled(bool enabled) {
    cFEScreen::SetEnabled(enabled);
    if (enabled)
        mGrid->SetHighlighted(true);
    else
        mGrid->SetHighlighted(false);
}

// Closes the box without a sound.
void cFEEditDeletePlayer::OnEditWaitOver(cFEMenuScreen* owner) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetCloseSound(0);
    popup->EndWait();
}

// Opens the editor.
void cFEEditDeletePlayer::OnEditWaitDone(cFEMenuScreen* owner) {
    cFEScreenName name;
    name = "EDIT";
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// The box closes after a second, and then the editor opens.
void cFEEditDeletePlayer::StartEdit() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetWait(this, 0, OnEditWaitDone, OnEditWaitOver, 14945, -1, 1.0f, 1);
    popup->Open();
}
