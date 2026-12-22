// feingamehrd.h: INGAMEHRD, the screen over the home run showdown.
#ifndef FEINGAMEHRD_H
#define FEINGAMEHRD_H

#include "common/frontend/screens/feminigamehud.h"

class cTPScene;

// Both batters of the home run showdown, each over a scene of their own.
class cFEIngameHrd : public cFEMiniGameHud {
public:
    cFEIngameHrd(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEIngameHrd() {}

    virtual void OnEnter();
    virtual void Update();

    virtual bool IsSplitScreen() { return true; }
    virtual void OnLeave();

private:
    void ShowMatchup(cTPScene* scene, cFEGroup* group);
    void ShowBatter(cTPScene* scene, cFEGroup* group);
};

#endif
