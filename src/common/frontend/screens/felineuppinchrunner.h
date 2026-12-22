// felineuppinchrunner.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupPinchRunner for that name.
#ifndef FELINEUPPINCHRUNNER_H
#define FELINEUPPINCHRUNNER_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEBatPitchInfo;
class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// CONFLINEUP2 with the PINCH_RUNNER stamp: puts a runner from the bench into the game. In progress.
class cFELineupPinchRunner : public cFEMenuScreen {
public:
    cFELineupPinchRunner(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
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
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void PickFromList1(int row);
    void PickFromList2(int row);

    // Shows the player of the selected row in the player information bar.
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Puts the given player of the second list into the game for the given one of the first.
    void SwapPlayers(int row1, int row2);
    int IsPlayerInfoShown();
    void Unk80480380();
    bool IsActivePlayerShown();

private:
    int mUnk134;
    cFEGridGroup* mCell1;
    cFEGridGroup* mCell2;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFEShapeList* mTeamLogo;
    cFETextList* mTeamName;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEBatPitchInfo* mBatPitchInfo;
    cFEGridGroup* mActiveGrid;
    int mPick1;
    int mPick2;
    int mUnk168[25];
    int mUnk1CC[25];
    int mUnk230;
};

#endif
