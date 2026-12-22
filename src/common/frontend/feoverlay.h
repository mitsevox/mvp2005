// feoverlay.h: what the screens that lie over another one are built on. It has no name in the
// game's data; ours is recorded in evidence.tsv.
#ifndef FEOVERLAY_H
#define FEOVERLAY_H

#include "common/frontend/fescreen.h"

// A screen that lies over the ones that are up, such as the popup and the keyboard. While it is
// open the player cannot use the screens under it, and the news ticker and the movie stand still.
class cFEOverlay : public cFEMenuScreen {
public:
    cFEOverlay(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFEOverlay();

    virtual void Init();
    // Whether a sound plays when it opens, and when the player leaves it.
    virtual void SetOpenSound(int hasSound) { mHasOpenSound = hasSound; }
    virtual void SetCloseSound(int hasSound) { mHasCloseSound = hasSound; }
    virtual void Open();
    virtual void Close();
    virtual void SetOwner(cFEMenuScreen* owner) { mOwner = owner; }
    // Puts it over the other screens, or takes it away and gives them back to the player.
    virtual void SetClosed(bool closed);
    virtual int HasOpenSound() { return mHasOpenSound; }
    virtual int HasCloseSound() { return mHasCloseSound; }

protected:
    enum { MAX_SCREENS = 100 };

    int mDisabledCount;
    int mWasMoviePaused; // the movie and the ticker stood still before it opened, and go on doing so
    int mWasTickerStopped;
    int mHasOpenSound;
    int mHasCloseSound;
    cFEMenuScreen* mOwner;
    cFEScreen* mDisabledScreens[MAX_SCREENS]; // the ones it took from the player
};

#endif
