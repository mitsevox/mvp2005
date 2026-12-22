// fefownerretire.h: FOWNERRETIRE, one of the menu screens. The factory (0x800BCF98) builds
// cFEFOwnerRetire for that name.
#ifndef FEFOWNERRETIRE_H
#define FEFOWNERRETIRE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The end of an owner's career: years, wins and losses, money and the worth of the stadium. In
// progress.
class cFEFOwnerRetire : public cFEMenuScreen {
public:
    cFEFOwnerRetire(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEFOwnerRetire();

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

private:
    cFEGridGroup* mCell;
};

#endif
