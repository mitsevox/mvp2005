// feteamsmatchup.h: TEAMSMATCHUP, the two clubs before the game.
#ifndef FETEAMSMATCHUP_H
#define FETEAMSMATCHUP_H

#include "common/frontend/fescreen.h"

// The two clubs that are going to play, with their logos and records, and the ballpark.
class cFETeamsMatchup : public cFEMenuScreen {
public:
    enum { COMMAND_BACK, COMMAND_ADVANCE };

    cFETeamsMatchup(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
};

#endif
