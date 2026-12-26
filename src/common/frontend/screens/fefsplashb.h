// fefsplashb.h: FSPLASHB, one of the menu screens. The factory (0x800BCF98) builds cFEFSplashB for
// that name.
#ifndef FEFSPLASHB_H
#define FEFSPLASHB_H

#include "common/frontend/fescreen.h"

class cFEScreenAnim;

// The title that franchise mode or owner mode opens with. In progress.
class cFEFSplashB : public cFEMenuScreen {
public:
    cFEFSplashB(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

private:
    cFEScreenAnim* mUnk134;
};

#endif
