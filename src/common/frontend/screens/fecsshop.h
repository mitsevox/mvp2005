// fecsshop.h: what the screens CSVENDORS and CSATTRACTIONS share: a shop for the owner of a club.
// It has no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FECSSHOP_H
#define FECSSHOP_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cOwnerItems;
class cOwnerLedger;

// One row for each thing that is for sale, and more about the selected one next to the grid.
class cFECsShop : public cFEMenuScreen {
public:
    cFECsShop(cOwnerItems* shop, const char* name, bool visible, bool enabled, int x,
              int y, int width, int height, int layer);

    virtual ~cFECsShop() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    // The account of the ledger that pays, an eOwnerExpense.
    virtual int GetAccount() = 0;
    virtual void FillGrid() = 0;
    // Writes one thing about an item into a cell.
    virtual void ShowCell(int what, cFEGridGroup* grid, int row, int column, int item);
    // Dims the rows that the owner cannot afford, and marks those with nothing left to buy.
    virtual void UpdateRows();
    // The bar has a button to buy and one to sell when that is possible.
    virtual void UpdateNavBar();
    virtual void UpdateSelected();
    // Writes the box about the selected item.
    virtual void ShowInfo() = 0;
    virtual void Trade(int item, int isSale);

protected:
    enum { SHOW_NAME, SHOW_PRICE, SHOW_COUNT, SHOW_YEARLY_COST, SHOW_TOTAL_COST, SHOW_EXPENSE };
    enum { COMMAND_BACK, COMMAND_BUY, COMMAND_SELL };

    // The rows are the items of the shop.
    void SetUpGrid();

    cFEGridGroup* mGrid;
    cFEGroup* mInfo;
    cFENavBar* mNavBar;
    cOwnerItems* mShop;
    cOwnerLedger* mLedger;
};

#endif
