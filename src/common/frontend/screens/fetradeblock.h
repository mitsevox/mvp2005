// fetradeblock.h: TRADEBLOCK, one of the menu screens. The factory (0x800BCF98) builds
// cFETradeBlock for that name.
#ifndef FETRADEBLOCK_H
#define FETRADEBLOCK_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The players that a franchise team offers for trade. In progress.
class cFETradeBlock : public cFEMenuScreen {
public:
    cFETradeBlock(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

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
    virtual void Unk228(int value);
    virtual void Unk230(int value, int value2);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    char mPad134[0xc]; // Not read yet.
    cFEGridGroup* mTeam;
    cFEGridGroup* mBlock;
    char mPad148[0xc0]; // Not read yet.
};

#endif
