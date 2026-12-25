// fecsattractions.h: CSATTRACTIONS, one of the menu screens. The factory (0x800BCF98) builds
// cFECsAttractions for that name.
#ifndef FECSATTRACTIONS_H
#define FECSATTRACTIONS_H

#include "common/database/ownerledger.h"
#include "common/frontend/screens/fecsshop.h"

// The people who entertain the fans between the innings.
class cFECsAttractions : public cFECsShop {
public:
    cFECsAttractions(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFECsAttractions() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);

    virtual int GetAccount() { return kOwnerExpenseStaff; }
    virtual void FillGrid();
    virtual void UpdateSelected();
    virtual void ShowInfo();
    virtual void Trade(int item, int isSale) { TradeSelected(); }
    // Asks before an item is bought or sold.
    virtual void AskToTrade(int isSale, int item);
    // Sells the selected one when the owner has it, or else buys it.
    virtual void TradeSelected();

private:
    static void OnTradeAnswer(int choice, cFEMenuScreen* owner);
};

#endif
