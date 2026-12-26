// fefownerbox.h: FOWNERBOX, one of the menu screens. The factory (0x800BCF98) builds cFEFOwnerBox
// for that name.
#ifndef FEFOWNERBOX_H
#define FEFOWNERBOX_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The owner's menu, in the owner mode of a franchise.
class cFEFOwnerBox : public cFEMenuScreen {
public:
    cFEFOwnerBox(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEFOwnerBox() {}

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

private:
    // What the buttons of the navigation bar do.
    enum eCommand { COMMAND_BACK, COMMAND_ACCEPT };

    cFEGridGroup* mMenu;
};

#endif
