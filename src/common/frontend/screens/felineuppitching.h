// felineuppitching.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupPitching for that name.
#ifndef FELINEUPPITCHING_H
#define FELINEUPPITCHING_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// CONFLINEUP2 with the PITCHING stamp: the pitching rotation and the bullpen of a team. In
// progress.
class cFELineupPitching : public cFEMenuScreen {
public:
    cFELineupPitching(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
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
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk230(int value, int value2);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void SetLineup(int lineup);

    void OnLeagueChanged();
    // Shows the player of the selected row in the player information bar.
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Fills both lists from the database.
    void UpdateLists();
    // Picks a player of the first list, or swaps the player with the one who is picked already.
    void PickFromList1(int row);
    // Picks a player of the second list, or swaps the player with the one who is picked already.
    void PickFromList2(int row);
    void Unk804834AC(int team);
    bool IsActivePlayerShown();
    int IsPlayerInfoShown();

private:
    int mUnk134;
    int mLineup;
    cFEGridGroup* mCell1;
    cFEGridGroup* mCell2;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFEShapeList* mTeamLogo;
    cFETextList* mTeamName;
    cFEGroup* mLineupGroup;
    cFETextList* mLineupList;
    cFETextList* mLeagueList;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEScreen* mBatPitchInfo;
    cFEGridGroup* mActiveGrid;
    int mPick1;
    int mPick2;
    char mPad178[0xc8]; // Not read yet.
    int mUnk240;
    bool mCanChangeTeam;
    int mUnk248;
    int mUnk24C;
};

#endif
