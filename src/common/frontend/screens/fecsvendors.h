// fecsvendors.h: CSVENDORS, one of the menu screens. The factory (0x800BCF98) builds
// cFECsVendors for that name.
#ifndef FECSVENDORS_H
#define FECSVENDORS_H

#include "common/frontend/screens/fecsshop.h"

// The stands that sell food, or with FE_STAMP_OWNERSBOX_STORE_ITEMS the stores
// that sell souvenirs.
class cFECsVendors : public cFECsShop {
public:
    cFECsVendors(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFECsVendors() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);

    virtual int GetAccount();
    virtual void FillGrid();
    virtual void UpdateSelected();
    virtual void ShowInfo();
    virtual void Trade(int item, int isSale);
    // Asks before an item is bought or sold.
    virtual void AskToTrade(int isSale, int item);

private:
    static void OnTradeAnswer(int choice, cFEMenuScreen* owner);

    int mIsSale; // what the user is asked about
};

#endif
