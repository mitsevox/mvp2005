// feawards.h: AWARDS, one of the menu screens. The factory (0x800BCF98) builds cFEAwards for that
// name.
#ifndef FEAWARDS_H
#define FEAWARDS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShape;
class cFEShapeList;
class cFEText;
class cFETextList;

const int AWARD_ROW_COUNT = 48;

// One award that can be won, in one of its categories.
struct sAwardRow {
    int mAward;
    int mCategory;
    int mUnk8;
    int mUnkC;
};

extern sAwardRow gAwardRows[AWARD_ROW_COUNT];

// The awards of the season and the players who won them. In progress.
class cFEAwards : public cFEMenuScreen {
public:
    cFEAwards(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);

    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    void FindWinnerOnce(int award, int unused);
    void SetTeam(int team);

    // Lists the awards of the chosen kind.
    void UpdateAwards();
    // Shows the player or team that won the chosen award.
    void ShowWinner();
    // Looks up who won an award.
    int FindWinner(int award);

private:
    int mUnk134;
    cFEGridGroup* mMenu;
    cFESpinGroup* mAwardSpin;
    cFESpinGroup* mCategorySpin;
    cFETextList* mAwardNames;
    cFETextList* mCategoryList;
    cFEShape* mAwardPicture;
    cFEText* mRecord;
    cFEShapeList* mTeamLogo;
    cFEShapeList* mBigTeamLogo;
    cFEShapeList* mTeamBar;
    cFEGroup* mTeamInfo;
    cFEPlayerInfoBar* mPlayerInfoBar;
    int mWinners[AWARD_ROW_COUNT]; // By row of the table; 0 until it is looked up.
    int mAwardCount;
    int mAwards[15];
};

#endif
