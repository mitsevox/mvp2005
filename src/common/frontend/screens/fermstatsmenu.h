// fermstatsmenu.h: RMSTATSMENU, one of the menu screens. The factory (0x800BCF98) builds
// cFERmStatsMenu for that name.
#ifndef FERMSTATSMENU_H
#define FERMSTATSMENU_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The menu that leads to the statistics, from the menu for the rosters. In progress.
class cFERmStatsMenu : public cFEMenuScreen {
public:
    cFERmStatsMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mCell;
};

#endif
