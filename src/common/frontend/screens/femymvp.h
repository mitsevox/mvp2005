// femymvp.h: MYMVP, one of the menu screens. The factory (0x800BCF98) builds cFEMyMvp for that
// name.
#ifndef FEMYMVP_H
#define FEMYMVP_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The menu of the user's profile and rewards.
class cFEMyMvp : public cFEMenuScreen {
public:
    cFEMyMvp(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void OfferProfile();

private:
    enum eCommand { COMMAND_PROFILES, COMMAND_ACCEPT, COMMAND_BACK };

    cFEGridGroup* mMenu;
};

#endif
