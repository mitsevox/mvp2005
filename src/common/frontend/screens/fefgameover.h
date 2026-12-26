// fefgameover.h: FGAMEOVER, one of the menu screens. The factory (0x800BCF98) builds cFEFGameOver
// for that name.
#ifndef FEFGAMEOVER_H
#define FEFGAMEOVER_H

#include "common/frontend/fescreen.h"

// The end of a franchise. The only way on is ADVANCE.
class cFEFGameOver : public cFEMenuScreen {
public:
    cFEFGameOver(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);
};

#endif
