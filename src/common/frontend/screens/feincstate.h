// feincstate.h: INCSTATE, one of the menu screens. The factory (0x800BCF98) builds cFEIncState for
// that name.
#ifndef FEINCSTATE_H
#define FEINCSTATE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// The owner's income statement: this year so far against what was expected. In progress.
class cFEIncState : public cFEMenuScreen {
public:
    cFEIncState(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    static void OnFailedClosed(int unused, cFEMenuScreen* owner);
    static void OnAdvanceClosed(int unused, cFEMenuScreen* owner);

private:
    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
    char mPad13C[0x10]; // Not read yet.
};

#endif
