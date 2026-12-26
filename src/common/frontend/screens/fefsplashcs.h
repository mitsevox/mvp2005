// fefsplashcs.h: FSPLASHCS, one of the menu screens. The factory (0x800BCF98) builds cFEFSplashCs
// for that name.
#ifndef FEFSPLASHCS_H
#define FEFSPLASHCS_H

#include "common/frontend/fescreen.h"

class cFEPopup;
class cFEScreenAnim;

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
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);

private:
    cFEScreenAnim* mUnk134;
    cFEPopup* mPopup;
};

#endif
