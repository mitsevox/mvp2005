// fefplayorsimmulti.h: FPLAYORSIMMULTI, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayOrSimMulti for that name.
#ifndef FEFPLAYORSIMMULTI_H
#define FEFPLAYORSIMMULTI_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPopup;

// The games of the day when a franchise has several users: each game gets its own choice between
// playing and simulating. In progress.
class cFEFPlayOrSimMulti : public cFEMenuScreen {
public:
    cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk238();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void ShowNoGame(int row);
    void SetUnk1AC(int value);

    void Unk8047B15C();

private:
    int mGameCount;
    int mUnk138;
    int mUnk13C;
    char mPad140[0x6c]; // Not read yet.
    int mUnk1AC;
    int mUnk1B0;
    int mUnk1B4;
    int mUnk1B8;
    int mUnk1BC;
    cFEGridGroup* mGameGrid;
    int mUnk1C4;
    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    char mPad1D0[0x4]; // Not read yet.
};

#endif
