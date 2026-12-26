// fefsuspendedlist.h: FSUSPENDEDLIST, one of the menu screens. The factory (0x800BCF98) builds
// cFEFSuspendedList for that name.
#ifndef FEFSUSPENDEDLIST_H
#define FEFSUSPENDEDLIST_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShape;
class cFEText;

// The franchise's suspended players, with a card for the selected one.
class cFEFSuspendedList : public cFEMenuScreen {
public:
    cFEFSuspendedList(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnTopBarChange(int value, int value2);

    // Fills the list with the suspended players of the team.
    void UpdateList();
    // Fills the card with the selected player and the suspension.
    void ShowSelectedPlayer();
    void UpdateNavBar();

private:
    // What the buttons of the navigation bar do.
    enum eCommand { COMMAND_BACK, COMMAND_OPEN_INFO, COMMAND_CLOSE_INFO };

    int mTeam;
    int mPlayers[25]; // 0x138 the rows of mCell; 0 first when nobody is suspended
    cFEGridGroup* mCell;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGroup* mPortrait;
    cFEGroup* mPlayerInfo;
    cFEShape* mFace;
    cFEText* mPlayerName;
    cFEText* mPosition;
    cFEText* mAverage;
    cFEText* mRunsBattedIn;
    cFEText* mHomeRuns;
};

#endif
