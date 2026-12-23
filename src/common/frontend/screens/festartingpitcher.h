// festartingpitcher.h: STARTINGPITCHER, where both sides pick who pitches first. The factory builds
// it for that name (0x800BCF98), which gives the class its name.
#ifndef FESTARTINGPITCHER_H
#define FESTARTINGPITCHER_H

#include "common/frontend/screens/fepitcherpanel.h"
#include "common/frontend/screens/fetwoteamscreen.h"

class cFEShapeList;

// Each side has one panel, and a user without an opponent does both. In a season a button
// of the bar opens the rotation of the club.
class cFEStartingPitcher : public cFETwoTeamScreen {
public:
    cFEStartingPitcher(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
        : cFETwoTeamScreen(name, visible, enabled, x, y, width, height, layer),
          mAwayPitcher(name, visible, enabled, x, y, width, height, layer),
          mHomePitcher(name, visible, enabled, x, y, width, height, layer) {}
    virtual ~cFEStartingPitcher() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

    virtual void OnCancel();

private:
    cFEShapeList* mAwayBar; // the colours of the clubs under the lists
    cFEShapeList* mHomeBar;
    cFEShapeList* mHomeGradient;
    cFEShapeList* mAwayGradient;
    cFEPitcherPanel mAwayPitcher;
    cFEPitcherPanel mHomePitcher;
};

#endif
