// felineuppitching.h: CONFLINEUP2, one of the menu screens. The factory (0x800BCF98) builds
// cFELineupPitching for that name.
#ifndef FELINEUPPITCHING_H
#define FELINEUPPITCHING_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cDatabaseTableManager;
class cFEBatPitchInfo;
class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// CONFLINEUP2 with the PITCHING stamp: the pitching rotation and the bullpen of a team.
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
    // Picks a player of the second list, or swaps the player with the one who is picked already.
    void PickFromList2(int row);
    void ShowTeam(unsigned int team);
    // Makes a pitcher of the bullpen a starter, and gives the starter the role that leaves open.
    void SwapPitchers(int row1, int row2);
    void UpdateNavBar();
    static void ShowPitcher(cDatabaseTableManager* tables, cFEGridGroup* grid, unsigned int player,
                            unsigned int* players, int row, int role);
    void EnableEmptyRows1(bool enabled);
    void EnableEmptyRows2(bool enabled);
    static void AssignPitchers(unsigned int team);
    // Whether a team has all its starters and a closer. If not, the user is asked what to do.
    bool CheckPitchers(unsigned int team);
    static void OnPitchersAnswer(int choice, cFEMenuScreen* owner);
    bool IsActivePlayerShown();
    bool IsPlayerInfoShown();

private:
    unsigned int mTeam;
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
    cFEBatPitchInfo* mBatPitchInfo;
    cFEGridGroup* mActiveGrid;
    int mPick1;
    int mPick2;
    unsigned int mPlayers1[25]; // 0x178 the pitchers of each list, row by row
    unsigned int mPlayers2[25]; // 0x1DC
    unsigned int mTeamToFix; // 0x240 it has too few pitchers
    bool mCanChangeTeam;
    bool mIsFranchise;
    bool mUpdateBackend; // 0x24C the game being played needs the new pitching staff
};

#endif
