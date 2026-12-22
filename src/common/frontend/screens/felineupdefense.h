// felineupdefense.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupDefense for that name.
#ifndef FELINEUPDEFENSE_H
#define FELINEUPDEFENSE_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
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

    void SetLineup(int lineup);
    void PickFromList1(int row);
    void PickFromList2(int row);

    void OnLeagueChanged();
    // Shows the player of the selected row in the player information bar.
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Fills both lists from the database.
    void UpdateLists();
    // Puts the given player of the bench at the position of the given fielder.
    void SwapWithBench(int fielder, int player);
    // Swaps the positions of two fielders.
    void SwapFielders(int from, int to);
    void Unk80453D84(int team);
    int IsPlayerInfoShown();
    void Unk8045373C();
    bool IsActivePlayerShown();

private:
    int mUnk134;
    int mLineup;
    cFEGridGroup* mCell1;
    cFEGridGroup* mCell2;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFEShapeList* mTeamLogo;
    cFETextList* mTeamName;
    cFETextList* mLineupList;
    cFETextList* mLeagueList;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEScreen* mBatPitchInfo;
    cFEGridGroup* mActiveGrid;
    int mPick1;
    int mPick2;
    char mPad174[0x64]; // Not read yet.
    int mBenchPlayers[25];
    int mUnk23C;
    int mUnk240;
    char mPad244[0x4]; // Not read yet.
};

#endif
