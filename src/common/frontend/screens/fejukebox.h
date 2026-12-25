// fejukebox.h: JUKEBOX, one of the menu screens. The factory (0x800BCF98) builds cFEJukebox for
// that name.
#ifndef FEJUKEBOX_H
#define FEJUKEBOX_H

#include "common/frontend/fecardaccess.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The jukebox: the songs of the game, with artist and album.
class cFEJukebox : public cFEMenuScreen, public cFECardAccess {
public:
    cFEJukebox(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFEJukebox() {}

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);

    void ToggleSelectedSong();
    static bool MayNotLeave();

    // Puts a song on the list of songs that are played, or takes it off.
    void ToggleSong(int row);
    // Whether a song is on the list, songs being one bit for each.
    bool IsSongOn(int songs, int song);
    // Shows on or off in a song's row.
    void ShowSong(int row);
    void RestoreSongs();
    static void OnDiscardAnswer(int choice, cFEMenuScreen* owner);

private:
    enum eCommand { COMMAND_BACK, COMMAND_ACCEPT };

    bool mChanged;
    cFEGridGroup* mCell;
    unsigned short mSongsOn; // one bit for each song that is played
    unsigned short mSongsBefore;
};

#endif
