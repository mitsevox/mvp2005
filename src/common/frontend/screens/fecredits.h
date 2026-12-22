// fecredits.h: CREDITS, one of the menu screens. The factory (0x800BCF98) builds cFECredits for
// that name.
#ifndef FECREDITS_H
#define FECREDITS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEText;

// The pages of the credits. In progress.
struct cCreditsPages {
    char mPad0[0xb90]; // Not read yet.
    int mPageCount;
};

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
    void NextPage();
    void Unk804EBCB4();
    static void PlayFilm();

private:
    cCreditsPages* mPages;
    char mPad138[0x4]; // Not read yet.
    cFENavBar* mNavBar;
    cFEGridGroup* mPersonCell;
    cFEGridGroup* mSongCell;
    cFEText* mCategory1Text1;
    cFEText* mCategory1Text2;
    cFEText* mCategory2Text3;
    cFEText* mCategory2Text4;
    int mPage;
    int mUnk15C;
    char mPad160[0x4]; // Not read yet.
    int mNextFrame;
    char mPad168[0x4]; // Not read yet.
    int mStopped;
    char mPad170[0x8]; // Not read yet.
    int mCanSkip;
    char mPad17C[0xc8]; // Not read yet.
};

#endif
