// fefticker.h: FTICKER, one of the menu screens. The factory (0x800BCF98) builds cFEFTicker for
// that name.
#ifndef FEFTICKER_H
#define FEFTICKER_H

#include "common/frontend/fescreen.h"

class cFEText;

// The line of news that runs across the franchise screens. In progress.
class cFEFTicker : public cFEMenuScreen {
public:
    cFEFTicker(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExited();
    virtual void Unk230(int value, int value2);

private:
    char mPad134[0x8]; // Not read yet.
    cFEText* mScrollText;
    char mPad140[0xfa8]; // Not read yet.
};

#endif
