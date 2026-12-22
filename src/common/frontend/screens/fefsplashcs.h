// fefsplashcs.h: FSPLASHCS, one of the menu screens. The factory (0x800BCF98) builds cFEFSplashCs
// for that name.
#ifndef FEFSPLASHCS_H
#define FEFSPLASHCS_H

#include "common/frontend/fescreen.h"

// The title that building a stadium opens with. In progress.
class cFEFSplashCs : public cFEMenuScreen {
public:
    cFEFSplashCs(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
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

private:
    int mUnk134;
    int mUnk138;
};

#endif
