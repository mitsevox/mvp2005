#include "common/frontend/screens/fejukebox.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fespingroup.h"
#include "common/audio/audio.h"

// The songs of the menus.
#define NUM_SONGS 9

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
    for (unsigned int song = 0; song < 9; song++)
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

// Always false.
bool cFEJukebox::Unk804E2108(int choice, int screen) {
    return false;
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
