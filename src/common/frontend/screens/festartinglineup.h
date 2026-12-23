// festartinglineup.h: STARTINGLINEUP, where both sides set their batting orders. The factory builds
// it for that name (0x800BCF98), which gives the class its name.
#ifndef FESTARTINGLINEUP_H
#define FESTARTINGLINEUP_H

#include "common/frontend/screens/felineuppanel.h"
#include "common/frontend/screens/fetwoteamscreen.h"

class cFEShapeList;

// Each side has one panel, and a user without an opponent does both.
class cFEStartingLineup : public cFETwoTeamScreen {
public:
    cFEStartingLineup(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer)
        : cFETwoTeamScreen(name, visible, enabled, x, y, width, height, layer),
          mAwayLineup(name, visible, enabled, x, y, width, height, layer),
          mHomeLineup(name, visible, enabled, x, y, width, height, layer), mAwayDone(0),
          mHomeDone(0) {}
    virtual ~cFEStartingLineup() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

    virtual void OnConfirm();

private:
    // Whether the user of a controller is on the button "Done", or has a warning to read.
    bool IsOnDone(int pad);
    bool IsWarningShown(int pad);

    cFELineupPanel mAwayLineup;
    cFELineupPanel mHomeLineup;
    cFEShapeList* mAwayBar; // the colours of the clubs under the lists
    cFEShapeList* mHomeBar;
    cFEShapeList* mHomeGradient;
    cFEShapeList* mAwayGradient;
    cFEGroup* mAwayDone;
    cFEGroup* mHomeDone;
};

#endif
