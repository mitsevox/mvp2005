// fefleaguenews.h: FLEAGUENEWS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFLeagueNews for that name.
#ifndef FEFLEAGUENEWS_H
#define FEFLEAGUENEWS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFEText;
class cFETextList;
class cFEVScroll;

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

    void SetTopic(int topic);
    void SetAwardRaces(bool all);

    void Unk80466F94();
    void Unk804673EC();
    void Unk80468490();
    void Unk80468628();
    void Unk80469274();
    void Unk80469C8C();
    // Lists the votes for the all-star teams.
    void ShowAllStarVoting();
    void Unk8046B390(int race);
    void ShowLeague();
    void Unk8046BBC0(int value);
    int Unk8046C5C0();

private:
    char mPad134[0x4]; // Not read yet.
    cFEGroup* mPage;
    cFEGroup* mReports;
    cFEGroup* mAllStarVoting;
    cFEGroup* mRaces;
    cFEGroup* mVScroll;
    cFEGroup* mActivePage;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamList;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueNameList;
    cFESpinGroup* mRaceSpin;
    cFETextList* mRaceList;
    cFETextList* mLeagueList;
    cFEVScroll* mActiveScroll;
    cFEGridGroup* mMvpRaceGrid;
    cFEGridGroup* mAwardsGrid;
    cFEGridGroup* mTransactionsGrid;
    cFEGridGroup* mActiveGrid;
    cFEGroup* mAllStarTitles;
    cFEText* mStatement;
    cFEElement* mVoteColumn1;
    cFEElement* mVoteColumn2;
    cFEElement* mVoteColumn3;
    cFEElement* mVoteColumn4;
    cFEElement* mVoteColumn5;
    char mPad19C[0x6c]; // Not read yet.
    int mTopic;
    bool mShowVotes;
    int mUnk210;
    char mPad214[0x8]; // Not read yet.
};

#endif
