// fesetpricing.h: SETPRICING, one of the menu screens. The factory (0x800BCF98) builds
// cFESetPricing for that name.
#ifndef FESETPRICING_H
#define FESETPRICING_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The owner's menu for prices and promotions. In progress.
class cFESetPricing : public cFEMenuScreen {
public:
    cFESetPricing(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFESetPricing();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mCell;
};

#endif
