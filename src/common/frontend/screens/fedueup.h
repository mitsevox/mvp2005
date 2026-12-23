// fedueup.h: DUEUP, the next batters.
#ifndef FEDUEUP_H
#define FEDUEUP_H

#include "common/frontend/fescreen.h"

class cInGameTeam;

// The three batters who are up next for the club in the field, and the score.
class cFEDueUp : public cFEMenuScreen {
public:
    cFEDueUp(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

    virtual void OnEnter();

private:
    void ShowBatters(int side, cInGameTeam* team);
    void ShowScore(int awayTeam, int homeTeam);
};

#endif
