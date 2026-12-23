// fegamestatus.h: GAMESTATUS, the score between two innings.
#ifndef FEGAMESTATUS_H
#define FEGAMESTATUS_H

#include "common/frontend/fescreen.h"

// The runs, hits and errors of both clubs, and the inning.
class cFEGameStatus : public cFEMenuScreen {
public:
    cFEGameStatus(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void OnEnter();
};

#endif
