// fedailyfinance.h: DAILYFINANCE, one of the menu screens. The factory (0x800BCF98) builds
// cFEDailyFinance for that name.
#ifndef FEDAILYFINANCE_H
#define FEDAILYFINANCE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cOwnerItems;
class cOwnerPrices;

// What the owner earned and spent on one day.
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

    // Lists the amounts, with or without the lines for the single items.
    void ShowPage(int showsItems);

private:
    enum eCommand { COMMAND_BACK, COMMAND_SHOW_ITEMS, COMMAND_HIDE_ITEMS };

    // What the lists of goods and of things to buy are for an account of the ledger, 0 for none.
    cOwnerPrices* GetPrices(int revenue);
    cOwnerItems* GetItems(int expense);

    // Add the lines of one game or account at the row and return the amount.
    int AddGame(cFEGridGroup* grid, int* row, int* game, int number, int showsItems);
    int AddRevenue(cFEGridGroup* grid, int* row, int account, int nameId, int totalNameId,
                   int showsItems);
    int AddExpense(cFEGridGroup* grid, int* row, int account, int nameId, int totalNameId,
                   int showsItems);

    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
};

#endif
