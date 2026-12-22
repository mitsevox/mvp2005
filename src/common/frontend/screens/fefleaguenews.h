// fefleaguenews.h: FLEAGUENEWS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFLeagueNews for that name.
#ifndef FEFLEAGUENEWS_H
#define FEFLEAGUENEWS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFEText;
class cFETextList;

// The franchise's league news: reports, all-star voting, award races and transactions. In progress.
class cFEFLeagueNews : public cFEMenuScreen {
public:
    cFEFLeagueNews(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void Init();
    virtual void OnEnter();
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
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void GetNextScreen(char* name);

private:
    char mPad134[0x4]; // Not read yet.
    cFEGroup* mPage;
    cFEGroup* mReports;
    cFEGroup* mAllStarVoting;
    cFEGroup* mRaces;
    cFEGroup* mVScroll;
    char mPad14C[0x4]; // Not read yet.
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamList;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueNameList;
    cFESpinGroup* mRaceSpin;
    cFETextList* mRaceList;
    cFETextList* mLeagueList;
    int mUnk16C;
    cFEGridGroup* mMvpRaceGrid;
    cFEGridGroup* mAwardsGrid;
    cFEGridGroup* mTransactionsGrid;
    char mPad17C[0x4]; // Not read yet.
    cFEGroup* mAllStarTitles;
    cFEText* mStatement;
    char mPad188[0x80]; // Not read yet.
    int mUnk208;
    int mUnk20C;
    int mUnk210;
    char mPad214[0x8]; // Not read yet.
};

#endif
