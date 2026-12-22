// fecpmenu.h: CPMENU, one of the menu screens. The factory (0x800BCF98) builds
// cFECpMenu for that name.
#ifndef FECPMENU_H
#define FECPMENU_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// The menu of the player editor: its rows are named after the screens they open.
class cFECpMenu : public cFEMenuScreen {
public:
    cFECpMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);

    virtual ~cFECpMenu() {}

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    // Has the user wait before the editor starts with a new player.
    virtual void StartNewPlayer();

private:
    enum { COMMAND_BACK, COMMAND_ACCEPT };

    static void OnWaitOver(cFEMenuScreen* owner);
    static void OnWaitDone(cFEMenuScreen* owner);

    cFENavBar* mNavBar;
    cFEGridGroup* mMenu;
};

#endif
