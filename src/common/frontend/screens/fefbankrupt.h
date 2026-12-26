// fefbankrupt.h: FBANKRUPT, one of the menu screens. The factory (0x800BCF98) builds cFEFBankrupt
// for that name.
#ifndef FEFBANKRUPT_H
#define FEFBANKRUPT_H

#include "common/frontend/fescreen.h"

// The end of an owner who has run out of money. The only way on is ADVANCE. In progress.
class cFEFBankrupt : public cFEMenuScreen {
public:
    cFEFBankrupt(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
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

private:
    char mPad134[0x4]; // Not read yet.
};

#endif
