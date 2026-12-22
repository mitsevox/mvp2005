// feinfomenu.h: INFOMENU, the menu of a season's schedule, standings and statistics. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINFOMENU_H
#define FEINFOMENU_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// Has a menu for each part of the year: the regular season, the playoffs and a tournament.
class cFEInfoMenu : public cFEMenuScreen {
public:
    cFEInfoMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);
    virtual ~cFEInfoMenu() {}

    virtual void OnEnter();
    virtual bool OnBack(int pad);
    virtual bool OnAccept(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mMenu;
};

#endif
