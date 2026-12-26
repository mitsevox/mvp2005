// emailsubmenu.h: a page of the front end's debug menu for the messages that an owner gets. The
// names are ours, after the line "Email SubMenu" that opens the page (evidence.tsv).
#ifndef EMAILSUBMENU_H
#define EMAILSUBMENU_H

#include "common/debug/debugmenu.h"

class cEmailSubMenu : public cMenuPages {
public:
    cEmailSubMenu(cMenuPages* parent);
    virtual ~cEmailSubMenu() {}

    virtual void Enter();
    virtual void Leave();
    virtual void Update();

private:
    cMenuYesNo mIncreaseSpam;     // 0x2E0
    cMenuYesNo mTestChampionMail; // 0x334
};

#endif
