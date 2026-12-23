// fepitcherinfo.h: PITCHERINFO, the card of one pitcher.
#ifndef FEPITCHERINFO_H
#define FEPITCHERINFO_H

#include "common/frontend/fescreen.h"

class cPlayer;

// A pitcher with his face and his statistics: the one who starts, the one who comes in, or the only
// one who warms up.
class cFEPitcherInfo : public cFEMenuScreen {
public:
    cFEPitcherInfo(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void OnEnter();
    virtual void OnExit();

private:
    void ShowPitcher(int side, cPlayer* pitcher, int isReliever);
};

#endif
