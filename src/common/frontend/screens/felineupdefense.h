// felineupdefense.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupDefense for that name.
#ifndef FELINEUPDEFENSE_H
#define FELINEUPDEFENSE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFETextList;

// CONFLINEUP2 with the DEFENSE stamp: who plays which position. In progress.
class cFELineupDefense : public cFEMenuScreen {
public:
    cFELineupDefense(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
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
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk230(int value, int value2);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

private:
    int mUnk134;
    int mUnk138;
    cFEGridGroup* mCell1;
    cFEGridGroup* mCell2;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFEShapeList* mTeamLogo;
    cFETextList* mTeamName;
    cFETextList* mLineupList;
    cFETextList* mLeagueList;
    int mUnk15C;
    int mUnk160;
    int mUnk164;
    int mUnk168;
    int mUnk16C;
    int mUnk170;
    char mPad174[0xc8]; // Not read yet.
    int mUnk23C;
    int mUnk240;
    char mPad244[0x4]; // Not read yet.
};

#endif
