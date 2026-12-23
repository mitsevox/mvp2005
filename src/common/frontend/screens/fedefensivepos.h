// fedefensivepos.h: DEFENSIVEPOS, the nine fielders.
#ifndef FEDEFENSIVEPOS_H
#define FEDEFENSIVEPOS_H

#include "common/frontend/fescreen.h"

// The nine fielders on a picture of the field, each with his face.
class cFEDefensivePos : public cFEMenuScreen {
public:
    cFEDefensivePos(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void OnEnter();
    virtual void OnExit();

private:
    void ShowFielders();
};

#endif
