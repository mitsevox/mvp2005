// fefleaguenews.h: FLEAGUENEWS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFLeagueNews for that name.
#ifndef FEFLEAGUENEWS_H
#define FEFLEAGUENEWS_H

#include "common/frontend/fescreen.h"

class cFEFTopBar;
class cFEGridGroup;
class cFEShapeList;
class cFEText;
class cFETextList;
class cFEVScroll;

// The franchise's league news: the trades, signings and releases, the injuries and the suspensions
// of a team or a league, the all-star voting and the races for the Cy Young and MVP awards.
class cFEFLeagueNews : public cFEMenuScreen {
public:
    // A trade, a signing or a release in the list of moves.
    struct cTransaction {
        enum { TRADE, SIGNING, RELEASE };

        int mKind;
        int mRow; // of the database's list of such moves
        int mDay;
        // The team that signed or released the player, or the one whose moves are listed.
        unsigned int mTeam;
    };

    // The most moves that are listed.
    enum { kMaxTransactions = 90 };

    // How many players are listed at a position of the all-star voting, and in the race for an
    // award.
    enum { kAllStarCandidates = 5, kRaceCandidates = 10 };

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
    void FillLeagues(bool withMinors);

    void ShowTeamTransactions();
    void ShowTransactions();
    void ListTransactions(const cTransaction* transactions, int count, unsigned int team);
    void ShowTeamInjuries();
    void ShowTeamSuspensions();
    void ShowInjuries();
    void ShowSuspensions();
    void ShowAllStars();
    void ShowAwardRace(int topic);
    void ShowLevel();
    void LightUserRows(int unk);
    bool CanScroll();

private:
    cFEFTopBar* mTopBar;
    cFEGroup* mPage;
    cFEGroup* mReports;
    cFEGroup* mAllStarVoting;
    cFEGroup* mRaces;
    cFEGroup* mVScroll;
    cFEGroup* mActivePage;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamList;
    cFESpinGroup* mLevelSpin; // the level of play of the teams in mTeamList
    cFETextList* mLevelList;
    // The league of LEAGUE_NEWS_TRANSACTIONS to LEAGUE_NEWS_MVP; for LEAGUE_NEWS_ALL_STARS only
    // once the teams are picked.
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFETextList* mVoteLeagueList; // the league of the all-star voting
    cFEVScroll* mActiveScroll;
    cFEGridGroup* mMvpRaceGrid;
    cFEGridGroup* mAwardsGrid;
    cFEGridGroup* mTransactionsGrid;
    cFEGridGroup* mActiveGrid;
    cFEGroup* mAllStarTitles;
    cFEText* mStatement; // stands in the place of an empty table
    cFEElement* mAwardRowLights[5];
    char mPad19C[0x14]; // Nothing reads or writes it. Perhaps the lights of five more rows.
    cFEElement* mTransactionRowLights[13];
    int mUserRows[9];    // a bit for each row that is about the user's club: 288 rows, unchecked
    int mTopic;          // eLeagueNewsTopic
    bool mShowsAllStars; // the all-star teams of this season are picked
    int mStatSet;        // of the players' statistics that the awards go by
    int mUserTeam;       // the major league club of the user's organization
    int mUserLeague;
};

#endif
