// feleaders.h: LEADERS, one of the menu screens. The factory (0x800BCF98) builds cFELeaders for
// that name.
#ifndef FELEADERS_H
#define FELEADERS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFETextList;

// The players who lead the league in one statistic. In progress.
class cFELeaders : public cFEMenuScreen {
public:
    cFELeaders(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFELeaders() {}

    virtual void Init();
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
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void ShowSelected(int value);

    // Lists the leaders in the given statistic.
    void ShowLeaders(int statistic, int value);
    static int GetIndexOfStat(int stat);
    bool IsStat(int index, int stat);

private:
    int mUnk134;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    int mUnk144;
    int mUnk148;
    int mUnk14C;
    cFESpinGroup* mCategorySpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mStatList;
    cFETextList* mLeagueList;
    cFEGridGroup* mFranchiseGrid;
    cFENavBar* mNavBar;
    int mUnk168;
    int mUnk16C;
    int mUnk170;
    cFEPlayerInfoBar* mPlayerInfoBar;
    char mPad178[0x208]; // Not read yet.
    int mUnk380;
};

#endif
