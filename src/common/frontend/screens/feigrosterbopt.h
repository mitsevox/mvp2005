// feigrosterbopt.h: IGROSTERBOPT, the manager's menu for the side at bat. The factory builds it
// for that name (0x800BCF98), which gives the class its name.
#ifndef FEIGROSTERBOPT_H
#define FEIGROSTERBOPT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// Leads to the substitutions for a batter or a runner. The game opens it by itself when a player
// of the side at bat cannot go on, and tells why.
class cFEIGRosterBOpt : public cFEMenuScreen {
public:
    cFEIGRosterBOpt(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEIGRosterBOpt() {}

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
    static void OnMessageRead(int choice, cFEMenuScreen* owner);
    void AttachNavBar();
    void EnableChoices();
    void Pick(int row);

    enum { CHOICE_PINCH_HIT, CHOICE_PINCH_RUN, CHOICE_DOUBLE_SWITCH };

    cFEGridGroup* mMenu;
    cFENavBar* mNavBar;
};

#endif
