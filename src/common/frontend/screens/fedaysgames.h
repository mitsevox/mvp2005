// fedaysgames.h: DAYSGAMES, one of the menu screens. The factory (0x800BCF98) builds cFEDaysGames
// for that name.
#ifndef FEDAYSGAMES_H
#define FEDAYSGAMES_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// All games of one day of the franchise, to play or simulate. In progress.
class cFEDaysGames : public cFEMenuScreen {
public:
    cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEDaysGames() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk228(int value);
    virtual void Unk230(int value, int value2);
    virtual void Unk240();

private:
    char mPad134[0x48]; // Not read yet.
    int mUnk17C;
    int mUnk180;
    int mUnk184;
    cFEGridGroup* mGameGrid;
    int mUnk18C;
    int mUnk190;
    char mPad194[0x4]; // Not read yet.
    int mUnk198;
};

#endif
