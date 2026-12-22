// fesearchtbs.h: SEARCHTBS, one of the menu screens. The factory (0x800BCF98) builds cFESearchTbs
// for that name.
#ifndef FESEARCHTBS_H
#define FESEARCHTBS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFETextList;

// Searches the players that the other teams of the franchise offer for trade. In progress.
class cFESearchTbs : public cFEMenuScreen {
public:
    cFESearchTbs(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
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
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk228(int value);

private:
    char mPad134[0xc]; // Not read yet.
    cFEGridGroup* mCell;
    cFESpinGroup* mSpin;
    cFETextList* mSpinList;
    char mPad14C[0x408]; // Not read yet.
};

#endif
