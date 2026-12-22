// fecsassets.h: CSASSETS, one of the menu screens. The factory (0x800BCF98) builds
// cFECsAssets for that name.
#ifndef FECSASSETS_H
#define FECSASSETS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cOwnerLedger;
class cStadiumUpgrade;

// All that the owner has bought for the ballpark, to sell it again: the stands, the stores, the
// staff and the parts of the building. In progress.
class cFECsAssets : public cFEMenuScreen {
public:
    cFECsAssets(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual ~cFECsAssets() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    virtual void FillGrid();
    virtual void ShowRow(int row);
    // The bar has a button to sell what is selected.
    virtual void UpdateNavBar();
    virtual void UpdateSelected();
    // Asks before something is sold.
    virtual void AskToSell(int row);
    virtual void Sell();
    // Writes what all the levels of a part of the building would bring.
    virtual void FormatUpgradeValue(cStadiumUpgrade* upgrade, unsigned short* text);

private:
    enum { MAX_ASSETS = 100 };
    enum { COMMAND_BACK, COMMAND_SELL };
    enum { ASSET_TITLE = -1, ASSET_STAND, ASSET_STORE, ASSET_STAFF, ASSET_UPGRADE };

    // What a row is for: something in a shop, or a part of the building.
    struct Asset {
        int mItem;
        int mKind;
    };

    static void OnSellAnswer(int choice, cFEMenuScreen* owner);

    cFEGridGroup* mGrid;
    cFEGroup* mInfo;
    cFENavBar* mNavBar;
    Asset mAssets[MAX_ASSETS];
    cOwnerLedger* mLedger;
};

#endif
