// feplayofftree.h: PLAYOFFTREE, one of the menu screens. The factory (0x800BCF98) builds
// cFEPlayoffTree for that name.
#ifndef FEPLAYOFFTREE_H
#define FEPLAYOFFTREE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFETextList;

// The tree of the playoffs, up to the champion. In progress.
class cFEPlayoffTree : public cFEMenuScreen {
public:
    cFEPlayoffTree(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEPlayoffTree() {}

    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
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

    void ShowLeague(int year, int round, int league);
    void Unk8050B220(int year, int round, int league);

private:
    char mPad134[0x4]; // Not read yet.
    cFETextList* mRoundList;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    char mPad144[0x1e8]; // Not read yet.
};

#endif
