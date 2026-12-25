// fegamerevenue.h: GAMEREVENUE, one of the menu screens. The factory (0x800BCF98) builds
// cFEGameRevenue for that name.
#ifndef FEGAMEREVENUE_H
#define FEGAMEREVENUE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cOwnerPrices;

// What the owner earned with one game.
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

    // Lists what the last home game brought in. The souvenirs and the concessions come with every
    // item or only with their sums; the tickets always show every item.
    void ShowPage(int showsItems);
    // Lists what was sold of one kind from a row on, and its sum. Returns the sum.
    float ShowSales(cFEGridGroup* grid, int* row, int account, int titleId, int totalId,
                    int showsItems);
    // The price list of a kind of revenue, or 0.
    cOwnerPrices* GetPrices(int account);

private:
    // What the buttons of the navigation bar do.
    enum eCommand { COMMAND_BACK, COMMAND_SHOW_ITEMS, COMMAND_SHOW_SUMS, COMMAND_DAILY_FINANCE };

    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
};

#endif
