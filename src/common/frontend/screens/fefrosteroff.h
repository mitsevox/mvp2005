// fefrosteroff.h: FROSTEROFF, one of the menu screens. The factory (0x800BCF98) builds
// cFEFRosterOff for that name.
#ifndef FEFROSTEROFF_H
#define FEFROSTEROFF_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// The franchise menu for the roster between two seasons: contracts and free agents. In progress.
class cFEFRosterOff : public cFEMenuScreen {
public:
    cFEFRosterOff(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    cFENavBar* mNavBar;
    cFEGridGroup* mCell;
};

#endif
