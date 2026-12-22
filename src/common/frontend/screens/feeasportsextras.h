// feeasportsextras.h: EASPORTSEXTRAS, one of the menu screens. The factory (0x800BCF98) builds
// cFEEaSportsExtras for that name.
#ifndef FEEASPORTSEXTRAS_H
#define FEEASPORTSEXTRAS_H

#include "common/frontend/fescreen.h"

// The menu of EA Sports extras, with the credits among them. In progress.
class cFEEaSportsExtras : public cFEMenuScreen {
public:
    cFEEaSportsExtras(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    bool mGoingBack;
};

#endif
