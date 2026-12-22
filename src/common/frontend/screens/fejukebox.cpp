#include "common/frontend/screens/fejukebox.h"

#include "common/frontend/fegridgroup.h"
#include "unk/audio.h"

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
    mCell->Unk348(true);
}

// Up was let go: the list of songs stops scrolling.
bool cFEJukebox::OnUpReleased(int pad) {
    mCell->OnUpReleased();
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
    cFEGroup* cell = (cFEGroup*)mCell->GetCell(row, 2);
    cell->GetType(FEELEMENT_SPIN_GROUP, true)->AsSpinGroup()->SetIndex(IsSongOn(mSongsOn, row) ? 0 : 1);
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
