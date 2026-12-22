// fegamerevenue.h: GAMEREVENUE, one of the menu screens. The factory (0x800BCF98) builds
// cFEGameRevenue for that name.
#ifndef FEGAMEREVENUE_H
#define FEGAMEREVENUE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// What the owner earned with one game. In progress.
class cFEGameRevenue : public cFEMenuScreen {
public:
    cFEGameRevenue(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

private:
    cFEGridGroup* mGrid;
    int mUnk138;
};

#endif
