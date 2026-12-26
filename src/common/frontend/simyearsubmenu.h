// simyearsubmenu.h: two pages of the front end's debug menu that play whole seasons without the
// user.
// The names are ours, after the lines "Sim Log Tuning" and "Owner Mode Sim Tool" that open the
// pages (evidence.tsv).
#ifndef SIMYEARSUBMENU_H
#define SIMYEARSUBMENU_H

#include "common/debug/debugmenu.h"

class cSimLogSubMenu : public cMenuPages {
public:
    cSimLogSubMenu(cMenuPages* parent);
    virtual ~cSimLogSubMenu() {}

    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuAction mSimYear;   // 0x2E0
    cMenuInt mYears;        // 0x32C
    cMenuChoice mDumpSpan;  // 0x394
};

class cOwnerSimSubMenu : public cMenuPages {
public:
    cOwnerSimSubMenu(cMenuPages* parent);
    virtual ~cOwnerSimSubMenu() {}

    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuAction mSimYear; // 0x2E0
    cMenuInt mYears;      // 0x32C
};

#endif
