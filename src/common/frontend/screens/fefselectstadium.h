// fefselectstadium.h: FSELECTSTADIUM, one of the menu screens. The factory (0x800BCF98) builds
// cFEFSelectStadium for that name.
#ifndef FEFSELECTSTADIUM_H
#define FEFSELECTSTADIUM_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The choice of a stadium for the owner of a franchise. In progress.
class cFEFSelectStadium : public cFEMenuScreen {
public:
    cFEFSelectStadium(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad) {}
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mGrid;
};

#endif
