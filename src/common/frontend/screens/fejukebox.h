// fejukebox.h: JUKEBOX, one of the menu screens. The factory (0x800BCF98) builds cFEJukebox for
// that name.
#ifndef FEJUKEBOX_H
#define FEJUKEBOX_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The jukebox: the songs of the game, with artist and album. In progress.
class cFEJukebox : public cFEMenuScreen {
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
    virtual void Unk228(int value);

    void ToggleSelectedSong();
    static bool Unk804E2108(int choice, int screen);

    // Puts a song on the list of songs that are played, or takes it off.
    void ToggleSong(int row);

private:
    char mPad134[0x4c]; // Not read yet.
    bool mChanged;
    cFEGridGroup* mCell;
    char mPad188[0x4]; // Not read yet.
};

#endif
