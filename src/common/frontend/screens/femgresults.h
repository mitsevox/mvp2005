// femgresults.h: MGRESULTS, what a minigame has done for the player who played it in a
// franchise. The factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEMGRESULTS_H
#define FEMGRESULTS_H

#include "common/frontend/fescreen.h"

// Shows the score, and how much the player's skills have changed.
class cFEMGResults : public cFEMenuScreen {
public:
    cFEMGResults(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEMGResults();

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);

private:
    cFEMenuScreen* mUnk134; // not read by the code matched so far
    unsigned int mEntry;    // the row and the list of the database that hold the result
    unsigned int mList;
};

#endif
