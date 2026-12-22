// femvprewards.h: MVPREWARDS, one of the menu screens. The factory (0x800BCF98) builds
// cFEMvpRewards for that name.
#ifndef FEMVPREWARDS_H
#define FEMVPREWARDS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// What the user has unlocked: teams, players, jerseys and stadiums, side by side. In progress.
class cFEMvpRewards : public cFEMenuScreen {
public:
    cFEMvpRewards(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    cFEGroup* mUser;
    cFEGridGroup* mCell;
    char mPad13C[0x4]; // Not read yet.
};

#endif
