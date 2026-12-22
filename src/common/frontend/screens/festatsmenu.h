// festatsmenu.h: STATSMENU, one of the menu screens. The factory (0x800BCF98) builds cFEStatsMenu
// for that name.
#ifndef FESTATSMENU_H
#define FESTATSMENU_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The menu that leads to the statistics. In progress.
class cFEStatsMenu : public cFEMenuScreen {
public:
    cFEStatsMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEStatsMenu() {}

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mFranchiseGrid;
};

#endif
