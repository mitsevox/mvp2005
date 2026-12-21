// fefsplash.h: FSPLASH, one of the menu screens. The factory (0x800BCF98) builds cFEFSplash for
// that name.
#ifndef FEFSPLASH_H
#define FEFSPLASH_H

#include "common/frontend/fescreen.h"

// The screen in front of franchise mode, with a button to go on and one to go back. In progress.
class cFEFSplash : public cFEMenuScreen {
public:
    cFEFSplash(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual void Unk238();
    virtual void Unk240();
    virtual bool Unk248(int value);
    virtual void GetNextScreen(char* name);
};

#endif
