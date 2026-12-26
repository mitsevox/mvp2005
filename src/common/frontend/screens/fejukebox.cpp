#include "common/frontend/screens/fejukebox.h"

#include "common/audio/audio.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// The songs of the menus.
#define NUM_SONGS 9

namespace {
// The texts that name a song.
struct SongTexts {
    int mTitle;
    int mArtist;
    int mAlbum;
};
const SongTexts kSongTexts[NUM_SONGS] = {
    {14181, 14180, 14182},
    {14184, 14183, 14185},
    {14187, 14186, 14188},
    {14190, 14189, 14191},
    {14193, 14192, 14194},
    {14196, 14195, 14197},
    {14199, 14198, 14200},
    {14202, 14201, 14203},
    {14205, 14204, 14206}
};
}  // namespace

// Reads from the player of the menu music which songs are played.
cFEJukebox::cFEJukebox(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), cFECardAccess(false),
      mChanged(false), mCell(NULL), mSongsOn(0xFFFF) {
    for (unsigned int i = 0; i < NUM_SONGS; i++) {
        if (!SongPlayer::Get()->IsSongOn(i))
            mSongsOn ^= 1 << i;
    }
}

// Finds the list of songs in the layout.
void cFEJukebox::Init() {
    cFEMenuScreen::Init();
    mCell = Get("CELL", true)->AsGridGroup();
    mCell->SetHighlightsRow(true);
}

// Moves up; the song that is left stops turning.
bool cFEJukebox::OnUp(int pad) {
    mCell->GetCell(mCell->GetRow(), 2)
        ->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->SetPressed(false);
    mCell->OnUp();
    return true;
}

// Up was let go: the list of songs stops scrolling.
bool cFEJukebox::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down; the song that is left stops turning.
bool cFEJukebox::OnDown(int pad) {
    mCell->GetCell(mCell->GetRow(), 2)
        ->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->SetPressed(false);
    mCell->OnDown();
    return true;
}

// Down was let go: the list of songs stops scrolling.
bool cFEJukebox::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Puts the selected song on the list of songs that are played, or takes it off.
void cFEJukebox::ToggleSelectedSong() {
    int row = mCell->GetRow();
    if (row >= 0) {
        ToggleSong(row);
        mCell->SetHighlighted(true);
    }
}

// Turns the selected song back.
bool cFEJukebox::OnLeft(int pad) {
    mCell->SetColumn(1);
    mCell->GetCell(mCell->GetRow(), 2)
        ->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->OnPrevious(true);
    return true;
}

// Stops turning the selected song back.
bool cFEJukebox::OnLeftReleased(int pad) {
    mCell->SetColumn(1);
    mCell->GetCell(mCell->GetRow(), 2)
        ->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->OnPreviousReleased();
    return true;
}

// Turns the selected song on.
bool cFEJukebox::OnRight(int pad) {
    mCell->SetColumn(1);
    mCell->GetCell(mCell->GetRow(), 2)
        ->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->OnNext(true);
    return true;
}

// Stops turning the selected song on.
bool cFEJukebox::OnRightReleased(int pad) {
    mCell->SetColumn(1);
    mCell->GetCell(mCell->GetRow(), 2)
        ->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->OnNextReleased();
    return true;
}

// Turns the nine songs on and off again as they were when the screen opened.
void cFEJukebox::RestoreSongs() {
    for (unsigned int song = 0; song < NUM_SONGS; song++)
        SongPlayer::Get()->SetSongOn(song, IsSongOn(mSongsBefore, song));
}

// The answer to the question whether to leave without keeping the changes.
void cFEJukebox::OnDiscardAnswer(int choice, cFEMenuScreen* owner) {
    cFEJukebox* screen = (cFEJukebox*)owner;
    if (choice == 1) {
        screen->RestoreSongs();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, screen);
    }
}

// The question whether to discard the changes has to be answered: the button to go back does not
// close it.
bool cFEJukebox::MayNotLeave() {
    return false;
}

// Leaves, after a question if a song was turned on or off, or keeps the changes in the saved
// options and leaves.
void cFEJukebox::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        if (mChanged) {
            popup->Set(this, OnDiscardAnswer, MayNotLeave, 13156, 2, -1, 1, 1001, 1000, 0, 0,
                       0, false);
            popup->Open();
        } else {
            OnDiscardAnswer(1, this);
        }
        break;
    }
    case COMMAND_ACCEPT: {
        gDatabase->GetSavedGameOptions()->mSongs = mSongsOn;
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Whether a song is on the list, songs being one bit for each.
bool cFEJukebox::IsSongOn(int songs, int song) {
    return (songs >> song) & 1;
}

// Shows on or off in a song's row. The first entry of the choice is on.
void cFEJukebox::ShowSong(int row) {
    cFEGroup* cell = mCell->GetCell(row, 2);
    cell->GetType(FEELEMENT_SPIN_GROUP, true)
        ->AsSpinGroup()
        ->SetIndex(IsSongOn(mSongsOn, row) ? 0 : 1);
}

// Lists the songs as artist and title, each with its choice of on or off, as the saved options have
// them. The screen has a button to accept the changes and one to go back.
void cFEJukebox::OnEnter() {
    cFEMenuScreen::OnEnter();
    mSongsBefore = mSongsOn = gDatabase->GetSavedGameOptions()->mSongs;
    mChanged = false;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->Add(0, 6666, COMMAND_ACCEPT);

    mCell->SetRowCount(NUM_SONGS, false);
    mCell->Init();
    mCell->SetColumn(1);
    for (unsigned int song = 0; song < NUM_SONGS; song++) {
        char number[32];
        unsigned short text[256];
        sprintf(number, "%d", song + 1);
        mCell->SetCellText(song, 0, number, FEELEMENT_TEXT);
        USTR_frombytes(text, (const unsigned char*)"");
        AppendText(text, gLocale->GetText(kSongTexts[song].mArtist));
        AppendText(text, " - \"");
        AppendText(text, gLocale->GetText(kSongTexts[song].mTitle));
        AppendText(text, "\"");
        mCell->SetCellText(song, 1, text, FEELEMENT_TEXT_BUTTON);
        ShowSong(song);
    }
    mCell->SetHighlighted(true);
}

// Shows the album of the song that the list has moved to.
void cFEJukebox::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        int row = grid->GetRow();
        if (row >= 0) {
            unsigned short text[256];
            USTR_frombytes(text, (const unsigned char*)"");
            AppendText(text, gLocale->GetText(14233));
            AppendText(text, " ");
            AppendText(text, gLocale->GetText(kSongTexts[row].mAlbum));
            Find("ALBUM", true)->AsText()->SetText(text);
            Find("ALBUM", true)->AsText()->SetVisible(true);
        } else {
            Find("ALBUM", true)->AsText()->SetVisible(false);
        }
    }
}

// Puts a song on the list of songs that are played, or takes it off, with a click.
void cFEJukebox::ToggleSong(int row) {
    mSongsOn ^= 1 << row;
    SongPlayer::Get()->SetSongOn(row, IsSongOn(mSongsOn, row));
    ShowSong(row);
    FrontendAudio::Get()->Play(163);
}

// The choice of a song was turned: puts it on the list or takes it off.
void cFEJukebox::OnSpin(cFESpinGroup* spin, bool next) {
    ToggleSelectedSong();
    mChanged = true;
}
