// fefinances.h: FINANCES, one of the menu screens. The factory (0x800BCF98) builds cFEFinances for
// that name.
#ifndef FEFINANCES_H
#define FEFINANCES_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The owner's menu of money matters. In progress.
class cFEFinances : public cFEMenuScreen {
public:
    cFEFinances(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);
    virtual ~cFEFinances();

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
