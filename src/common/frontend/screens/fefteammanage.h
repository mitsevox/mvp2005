// fefteammanage.h: FTEAMMANAGE, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTeamManage for that name.
#ifndef FEFTEAMMANAGE_H
#define FEFTEAMMANAGE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The franchise menu that leads to the jobs of running the team. In progress.
class cFEFTeamManage : public cFEMenuScreen {
public:
    cFEFTeamManage(const char* name, bool visible, bool enabled, int x, int y, int width,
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
    cFEGridGroup* mFranchiseGrid;
};

#endif
