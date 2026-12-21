// felineuppinchhitter.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupPinchHitter for that name.
#ifndef FELINEUPPINCHHITTER_H
#define FELINEUPPINCHHITTER_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// CONFLINEUP2 with the PINCH_HITTER or DEFENSIVE_SUB stamp: puts a player from the bench into the
// game. In progress.
class cFELineupPinchHitter : public cFEMenuScreen {
public:
    cFELineupPinchHitter(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

private:
    int mUnk134;
    cFEGridGroup* mCell1;
    cFEGridGroup* mCell2;
    int mUnk140;
    int mUnk144;
    int mUnk148;
    int mUnk14C;
    int mUnk150;
    int mUnk154;
    char mPad158[0xc8]; // Not read yet.
    int mUnk220;
    int mUnk224;
    int mUnk228;
    int mUnk22C;
};

#endif
