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

// The rows of the table of the awards: each award of each league, and of each position where it has
// them.
enum eAwardRow {
    AWARD_ROW_WORLD_SERIES_MVP,
    AWARD_ROW_AMERICAN_SERIES,
    AWARD_ROW_NATIONAL_SERIES,
    AWARD_ROW_AMERICAN_MVP,
    AWARD_ROW_NATIONAL_MVP,
    AWARD_ROW_AMERICAN_CY_YOUNG,
    AWARD_ROW_NATIONAL_CY_YOUNG,
    AWARD_ROW_AMERICAN_ROOKIE,
    AWARD_ROW_NATIONAL_ROOKIE,
    AWARD_ROW_AMERICAN_RELIEVER,
    AWARD_ROW_NATIONAL_RELIEVER,
    AWARD_ROW_AMERICAN_SLUGGER_DH,
    AWARD_ROW_AMERICAN_SLUGGER_C,
    AWARD_ROW_AMERICAN_SLUGGER_1B,
    AWARD_ROW_AMERICAN_SLUGGER_2B,
    AWARD_ROW_AMERICAN_SLUGGER_3B,
    AWARD_ROW_AMERICAN_SLUGGER_SS,
    AWARD_ROW_AMERICAN_SLUGGER_OF1,
    AWARD_ROW_AMERICAN_SLUGGER_OF2,
    AWARD_ROW_AMERICAN_SLUGGER_OF3,
    AWARD_ROW_NATIONAL_SLUGGER_P,
    AWARD_ROW_NATIONAL_SLUGGER_C,
    AWARD_ROW_NATIONAL_SLUGGER_1B,
    AWARD_ROW_NATIONAL_SLUGGER_2B,
    AWARD_ROW_NATIONAL_SLUGGER_3B,
    AWARD_ROW_NATIONAL_SLUGGER_SS,
    AWARD_ROW_NATIONAL_SLUGGER_OF1,
    AWARD_ROW_NATIONAL_SLUGGER_OF2,
    AWARD_ROW_NATIONAL_SLUGGER_OF3,
    AWARD_ROW_AMERICAN_GLOVE_P,
    AWARD_ROW_AMERICAN_GLOVE_C,
    AWARD_ROW_AMERICAN_GLOVE_1B,
    AWARD_ROW_AMERICAN_GLOVE_2B,
    AWARD_ROW_AMERICAN_GLOVE_3B,
    AWARD_ROW_AMERICAN_GLOVE_SS,
    AWARD_ROW_AMERICAN_GLOVE_OF1,
    AWARD_ROW_AMERICAN_GLOVE_OF2,
    AWARD_ROW_AMERICAN_GLOVE_OF3,
    AWARD_ROW_NATIONAL_GLOVE_P,
    AWARD_ROW_NATIONAL_GLOVE_C,
    AWARD_ROW_NATIONAL_GLOVE_1B,
    AWARD_ROW_NATIONAL_GLOVE_2B,
    AWARD_ROW_NATIONAL_GLOVE_3B,
    AWARD_ROW_NATIONAL_GLOVE_SS,
    AWARD_ROW_NATIONAL_GLOVE_OF1,
    AWARD_ROW_NATIONAL_GLOVE_OF2,
    AWARD_ROW_NATIONAL_GLOVE_OF3,
    AWARD_ROW_ALL_STAR_MVP,
    AWARD_ROW_COUNT
};

// What an award is given in: a league, or a position in a league. The table has no award for the
// ones from 3 to 8.
enum eAwardCategory {
    CATEGORY_NONE,
    CATEGORY_AMERICAN,
    CATEGORY_NATIONAL,
    CATEGORY_3,
    CATEGORY_4,
    CATEGORY_5,
    CATEGORY_6,
    CATEGORY_7,
    CATEGORY_8,
    CATEGORY_AMERICAN_P,
    CATEGORY_AMERICAN_DH,
    CATEGORY_AMERICAN_C,
    CATEGORY_AMERICAN_1B,
    CATEGORY_AMERICAN_2B,
    CATEGORY_AMERICAN_3B,
    CATEGORY_AMERICAN_SS,
    CATEGORY_AMERICAN_OF1,
    CATEGORY_AMERICAN_OF2,
    CATEGORY_AMERICAN_OF3,
    CATEGORY_NATIONAL_P,
    CATEGORY_NATIONAL_C,
    CATEGORY_NATIONAL_1B,
    CATEGORY_NATIONAL_2B,
    CATEGORY_NATIONAL_3B,
    CATEGORY_NATIONAL_SS,
    CATEGORY_NATIONAL_OF1,
    CATEGORY_NATIONAL_OF2,
    CATEGORY_NATIONAL_OF3
};

// One award that can be won, in one of its categories.
struct sAwardRow {
    int mAward;    // an eHonorEntry
    int mCategory; // an eAwardCategory
    int mIsPlayer; // a player wins it, not a club
    int mPicture;
};

// What an award is called, by eHonorEntry.
struct sAwardName {
    int mName;
    int mUnk4; // not read by this screen
};

extern sAwardName sAwardNames[];

extern sAwardRow gAwardRows[AWARD_ROW_COUNT];

// The awards of the season and the players who won them.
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

    void FindWinnerOnce(int row);
    int GetSelectedRow();
    void SetTeam(int team);

    void UpdateAwards();
    void ShowWinner();
    int FindWinner(int row);

private:
    int mPlayoffRound; // an ePlayoffRound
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
