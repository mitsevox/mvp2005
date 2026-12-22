// fecsitemprice.h: the prices of food or of souvenirs, one of the menu screens. The factory
// (0x800BCF98) builds cFECsItemPrice for the name CSITEMPRICE.
#ifndef FECSITEMPRICE_H
#define FECSITEMPRICE_H

#include "common/frontend/screens/fecspricelist.h"

// Which of the two it shows depends on the stamp.
class cFECsItemPrice : public cFECsPriceList {
public:
    cFECsItemPrice(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFECsItemPrice() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void SetUpGraph();
    virtual void FillGrid();
    virtual void UpdateSelected();
    virtual void ShowSalesGraph(int item);
    virtual void EnableRows();
    virtual int GetAccount();
};

#endif
