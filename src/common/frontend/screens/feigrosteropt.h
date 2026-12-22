// feigrosteropt.h: IGROSTEROPT, the manager's menu of the pause menu. The factory builds it for
// that name (0x800BCF98), which gives the class its name.
#ifndef FEIGROSTEROPT_H
#define FEIGROSTEROPT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// Leads to what the manager can do: the menu for the side at bat or the one for the side in the
// field, and the rosters of both clubs.
class cFEIGRosterOpt : public cFEMenuScreen {
public:
    cFEIGRosterOpt(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEIGRosterOpt() {}

    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);
    virtual void OnNavBar(int command, int pad);

private:
    void AttachNavBar();
    void Pick(int row);
    void OpenManagerMenu(int isOpponent);

    enum { CHOICE_BATTING, CHOICE_FIELDING, CHOICE_ROSTER, CHOICE_OPPONENT_ROSTER };

    cFEGridGroup* mMenu;
    cFENavBar* mNavBar;
};

#endif
