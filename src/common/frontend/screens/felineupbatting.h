// felineupbatting.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupBatting for that name.
#ifndef FELINEUPBATTING_H
#define FELINEUPBATTING_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEBatPitchInfo;
class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// CONFLINEUP2 with the BATTING stamp: the batting order of a team, next to the players on the
// bench.
class cFELineupBatting : public cFEMenuScreen {
public:
    cFELineupBatting(const char* name, bool visible, bool enabled, int x, int y, int width,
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
    virtual void OnTopBarChange(int league, int team);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void SetLineup(int lineup);

    void OnLeagueChanged();
    // Shows how the player of the selected row bats and pitches on the card (BATPITCHINFO).
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Fills both lists from the database.
    void UpdateLists();
    // Picks a player of the first list, or swaps the player with the one who is picked already.
    void PickFromList1(int row);
    void PickFromList2(int row);
    bool IsPlayerInfoShown();
    void ShowTeam(unsigned int team);
    // Puts a player from the bench at a place in the batting order.
    void SwapPlayers(int row1, int row2);
    void UpdateNavBar();
    // Whether a team's lineups are complete. If not, the user is asked what to do about it.
    bool CheckLineups(unsigned int team);
    static void OnLineupsAnswer(int choice, cFEMenuScreen* owner);
    bool IsActivePlayerShown();

private:
    unsigned int mTeam;
    int mLineup;
    cFEGridGroup* mCell1;
    cFEGridGroup* mCell2;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLineupList;
    cFETextList* mLeagueList;
    cFEShapeList* mTeamLogo;
    cFETextList* mTeamName;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEBatPitchInfo* mBatPitchInfo;
    cFEGridGroup* mActiveGrid;
    int mPick1;
    int mPick2;
    int mEmptyRow; // 0x174 the last place of the order without a player
    unsigned int mPlayers1[25]; // 0x178 the players of each list, row by row
    unsigned int mPlayers2[25]; // 0x1DC
    bool mCanChangeLineup; // 0x240
    unsigned int mTeamToFix; // 0x244 its lineups are incomplete
    bool mIsFranchise;
};

#endif
