// fecsupgrade.h: CSUPGRADE, one of the menu screens. The factory (0x800BCF98) builds cFECsUpgrade
// for that name.
#ifndef FECSUPGRADE_H
#define FECSUPGRADE_H

#include "common/frontend/fescreen.h"

class DatabaseWeightCollection;
class cFEGridGroup;

// One part of the user's own stadium: the levels it can be built up to and what they cost. In
// progress.
class cFECsUpgrade : public cFEMenuScreen {
public:
    cFECsUpgrade(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFECsUpgrade() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);

    // Shows the picture and the cost of the given level.
    void ShowLevel(int level);

private:
    cFEGridGroup* mLevels;
    cFEGroup* mInfo;
    DatabaseWeightCollection* mCollection;
    int mUnk140;
    int mUnk144;
};

#endif
