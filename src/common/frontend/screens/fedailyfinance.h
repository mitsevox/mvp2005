// fedailyfinance.h: DAILYFINANCE, one of the menu screens. The factory (0x800BCF98) builds
// cFEDailyFinance for that name.
#ifndef FEDAILYFINANCE_H
#define FEDAILYFINANCE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// What the owner earned and spent on one day. In progress.
class cFEDailyFinance : public cFEMenuScreen {
public:
    cFEDailyFinance(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    // Lists the amounts of the given page.
    void ShowPage(int page);

private:
    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
};

#endif
