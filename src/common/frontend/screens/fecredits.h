// fecredits.h: CREDITS, one of the menu screens. The factory (0x800BCF98) builds cFECredits for
// that name.
#ifndef FECREDITS_H
#define FECREDITS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEText;

// The people who made the game, and its songs. In progress.
class cFECredits : public cFEMenuScreen {
public:
    cFECredits(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFECredits();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnButton3(int pad);

    void SetUnk15C(int value);

private:
    char mPad134[0xc]; // Not read yet.
    cFEGridGroup* mPersonCell;
    cFEGridGroup* mSongCell;
    cFEText* mCategory1Text1;
    cFEText* mCategory1Text2;
    cFEText* mCategory2Text3;
    cFEText* mCategory2Text4;
    char mPad158[0x4]; // Not read yet.
    int mUnk15C;
    char mPad160[0x4]; // Not read yet.
    int mNextFrame;
    char mPad168[0x10]; // Not read yet.
    int mCanSkip;
    char mPad17C[0xc8]; // Not read yet.
};

#endif
