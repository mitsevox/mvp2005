// feingametuningsel.h: INGAMETUNINGSEL, the choice of tuning options in the pause menu.
#ifndef FEINGAMETUNINGSEL_H
#define FEINGAMETUNINGSEL_H

#include "common/frontend/fescreen.h"

class cFENavBar;

// The kinds of tuning options, reached from the options in the pause menu.
class cFEIngameTuningSel : public cFEMenuScreen {
public:
    cFEIngameTuningSel(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual bool OnButton4(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnAccept(int pad);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual void SetEnabled(bool enabled);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    cFEGridGroup* mMenu;
    cFENavBar* mNavBar;
};

#endif
