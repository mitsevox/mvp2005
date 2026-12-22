// fecsupgrademenu.h: CSUPGRADEMENU, one of the menu screens. The factory (0x800BCF98) builds
// cFECsUpgradeMenu for that name.
#ifndef FECSUPGRADEMENU_H
#define FECSUPGRADEMENU_H

#include "common/frontend/fescreen.h"

class DatabaseWeightCollection;
class cFEGridGroup;

// The parts of the user's own stadium that can be built up. In progress.
class cFECsUpgradeMenu : public cFEMenuScreen {
public:
    cFECsUpgradeMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFECsUpgradeMenu() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    // Shows the given part of the stadium and what its next level costs.
    void ShowPart(int part);

private:
    cFEGridGroup* mMenu;
    cFEGroup* mInfo;
    DatabaseWeightCollection* mCollection;
};

#endif
