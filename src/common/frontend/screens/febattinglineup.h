// febattinglineup.h: BATTINGLINEUP, the batting order of a club.
#ifndef FEBATTINGLINEUP_H
#define FEBATTINGLINEUP_H

#include "common/frontend/fescreen.h"

// The batting order of one of the clubs, the one whose overlay a script has asked for.
class cFEBattingLineup : public cFEMenuScreen {
public:
    enum { COMMAND_BACK, COMMAND_ADVANCE };

    cFEBattingLineup(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);

private:
    void HideLineup(int side);
    void ShowLineup(int side);
    void FillLineup(int side, cFEGroup* group);

    cFEGroup* mHomeLineup; // 0x134
    cFEGroup* mAwayLineup; // 0x138
};

#endif
