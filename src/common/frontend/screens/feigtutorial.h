// feigtutorial.h: IGTUTORIAL, the rules of a minigame.
#ifndef FEIGTUTORIAL_H
#define FEIGTUTORIAL_H

#include "common/frontend/fescreen.h"

// Explains the minigame before it starts. A player of either side can go on.
class cFEIGTutorial : public cFEMenuScreen {
public:
    cFEIGTutorial(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEIGTutorial() {}

    virtual void OnEnter();
    virtual void OnExit();
    virtual void Update();
    virtual void OnNavBar(int command, int pad);

private:
    int mHomeController;
    int mAwayController;
};

#endif
