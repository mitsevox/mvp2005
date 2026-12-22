// festandings.h: STANDINGS, one of the menu screens. The factory (0x800BCF98) builds cFEStandings
// for that name.
#ifndef FESTANDINGS_H
#define FESTANDINGS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFETextList;

// The standings of one group of teams, or the race for the wild card. In progress.
class cFEStandings : public cFEMenuScreen {
public:
    cFEStandings(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEStandings() {}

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
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk230(int value, int value2);

    // Lists the teams of the group with their records.
    void UpdateStandings();
    void Unk8051095C();

private:
    cFESpinGroup* mTeamSpin;
    cFETextList* mTeamList;
    cFEGridGroup* mCell;
    cFEGroup* mFranchiseGroup;
    char mPad144[0x4]; // Not read yet.
    cFENavBar* mNavBar;
    int mUnk14C;
    int mUnk150;
    int mUnk154;
    int mUnk158;
    int mUnk15C;
};

#endif
