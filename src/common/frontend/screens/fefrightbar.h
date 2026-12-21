// fefrightbar.h: FRIGHTBAR, one of the menu screens. The factory (0x800BCF98) builds cFEFRightBar
// for that name.
#ifndef FEFRIGHTBAR_H
#define FEFRIGHTBAR_H

#include "common/frontend/fescreen.h"

// The panel at the right of the franchise's main menu: the next games, the standings, the ratings
// of the manager or the owner, and what else the user turns to. In progress.
class cFEFRightBar : public cFEMenuScreen {
public:
    cFEFRightBar(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk230(int value, int value2);
    virtual void Unk238();

private:
    char mPad134[0x4]; // Not read yet.
    int mUnk138;
    char mPad13C[0x1c]; // Not read yet.
};

#endif
