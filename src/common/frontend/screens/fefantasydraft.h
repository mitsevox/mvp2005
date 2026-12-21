// fefantasydraft.h: FANTASYDRAFT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFantasyDraft for that name.
#ifndef FEFANTASYDRAFT_H
#define FEFANTASYDRAFT_H

#include "common/frontend/fescreen.h"

// The start of a fantasy draft, in which every team picks its players anew. Every button goes on to
// the next screen.
class cFEFantasyDraft : public cFEMenuScreen {
public:
    cFEFantasyDraft(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
};

#endif
