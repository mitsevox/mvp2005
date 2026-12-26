// festandings.h: STANDINGS, one of the menu screens. The factory (0x800BCF98) builds cFEStandings
// for that name.
#ifndef FESTANDINGS_H
#define FESTANDINGS_H

#include "common/database/standings.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFETextList;

// The standings of one group of teams, or the race for the wild card.
class cFEStandings : public cFEMenuScreen {
public:
    // What the screen shows the standings of.
    enum eKind { KIND_SEASON, KIND_FRANCHISE, KIND_SPRING_TRAINING };
    // What the buttons in the bar do.
    enum eCommand { COMMAND_BACK, COMMAND_ADVANCE, COMMAND_HALF };
    enum { MAX_TEAMS = 16 };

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
    virtual void OnTopBarChange(int value, int value2);

    // Lists the divisions, or the groups of spring training, that can be turned through.
    void ListDivisions();
    // Ranks the teams of a group of spring training.
    void FindSpringStandings(cDivisionStandings* standings, int group);
    // Lists the teams of the group with their records.
    void UpdateStandings();

private:
    cFESpinGroup* mTeamSpin;
    cFETextList* mTeamList;
    cFEGridGroup* mCell;
    cFEGroup* mFranchiseGroup;
    char mPad144[0x4]; // Not read yet.
    cFENavBar* mNavBar;
    int mKind;        // eKind
    int mStatSet;     // whose totals the last five columns show
    int mUnk154;      // only set to 0
    int mFirstColumn; // where the columns start, less 3
    int mIsFirstHalf; // shows the first half of a season in two halves
};

#endif
