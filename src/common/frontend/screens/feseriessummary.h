// feseriessummary.h: SERIESSUMMARY, one of the menu screens. The factory (0x800BCF98) builds
// cFESeriesSummary for that name.
#ifndef FESERIESSUMMARY_H
#define FESERIESSUMMARY_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The games of one playoff series. The two teams stay at the left while the games scroll. In
// progress.
class cFESeriesSummary : public cFEMenuScreen {
public:
    cFESeriesSummary(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFESeriesSummary() {}

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);

private:
    cFEGridGroup* mCell;
    cFEGridGroup* mTeamsGrid;
};

#endif
