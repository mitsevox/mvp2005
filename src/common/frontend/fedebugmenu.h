// fedebugmenu.h: the programmers' menu of the front end. The names are
// ours (evidence.tsv).
#ifndef FEDEBUGMENU_H
#define FEDEBUGMENU_H

#include "common/debug/debugmenu.h"

// The menu's own pages and what is on them. In progress.
class cFEDebugMenu : public cMenuPages {
public:
    cFEDebugMenu(int);

    // How many MVP Points "Add Points" gives.
    float GetPoints() const { return mPoints.GetValue(); }

private:
    char mPad2E0[0x1B00];
    cMenuFloat mPoints; // 0x1DE0 "MVP Points"
    char mPad1E44[0x22E4];
};

// The front end's own debug menu.
extern cFEDebugMenu* lbl_8061B9A0;

#endif
