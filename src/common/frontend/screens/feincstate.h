// feincstate.h: INCSTATE, one of the menu screens. The factory (0x800BCF98) builds cFEIncState for
// that name.
#ifndef FEINCSTATE_H
#define FEINCSTATE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;
class cOwnerItems;
class cOwnerPrices;

// The owner's income statement: this year so far against what was expected.
class cFEIncState : public cFEMenuScreen {
public:
    cFEIncState(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    static void OnFailedClosed(int unused, cFEMenuScreen* owner);
    static void OnAdvanceClosed(int unused, cFEMenuScreen* owner);

private:
    enum eCommand { COMMAND_BACK, COMMAND_SHOW_ITEMS, COMMAND_HIDE_ITEMS, COMMAND_CONTINUE };

    // What the lists of goods and of things to buy are for an account of the ledger, 0 for none.
    cOwnerPrices* GetPrices(int revenue);
    cOwnerItems* GetItems(int expense);

    // Lists the amounts, with or without the lines for the single items.
    void ShowStatement(int showsItems);
    // Add the lines of one account at the row, and its amounts to the two totals.
    void AddRevenue(cFEGridGroup* grid, int* row, int account, int nameId, int totalNameId,
                    int showsItems, int* total, int* expectedTotal);
    void AddExpense(cFEGridGroup* grid, int* row, int account, int nameId, int totalNameId,
                    int showsItems, int* total, int* expectedTotal);

    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
    int mHasLoss;
    int mExpectsLoss;
    int mShowsOneColumn; // of amounts, those so far; what is expected does not show
    cFEPopup* mPopup;
};

#endif
