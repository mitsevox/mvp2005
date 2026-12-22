// feplayerstats.h: PLAYERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFEPlayerStats for that name.
#ifndef FEPLAYERSTATS_H
#define FEPLAYERSTATS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFETextList;

// The statistics of the players of a team or a league. In progress.
class cFEPlayerStats : public cFEMenuScreen {
public:
    cFEPlayerStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEPlayerStats() {}

    virtual void Init();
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
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk228(int value);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

private:
    cFEGridGroup* mCell;
    cFESpinGroup* mTeamSpin;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamNames;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    char mPad14C[0x4]; // Not read yet.
    int mUnk150;
    cFEScreen* mUnk154;
    int mUnk158;
    char mPad15C[0x80]; // Not read yet.
    int mUnk1DC;
    int mUnk1E0;
    int mUnk1E4;
    char mPad1E8[0x4]; // Not read yet.
};

#endif
