// fesettings.h: what the front end's screens hand to each other: which version of a shared screen
// to open, and the teams, players and days picked so far. The path and every name here are ours
// (evidence.tsv).
#ifndef FESETTINGS_H
#define FESETTINGS_H

#include "common/database/databasecompactrow.h"
#include "common/database/databaserows.h"
#include "common/database/picklist.h"
#include "common/frontend/festamps.h"
#include "common/calendar.h"

// The database's team codes.
extern const char* sTeamNames[];

// The playoff series the game belongs to.
struct cFESeries {
    int mRound;      // -1 no playoffs, 0 division series, 1 championship series, 2 World Series
    int mWins[2];    // the games that the visitors and the home team have won
    int mLength;     // the most games it can take
};

// The topics of the league news. The first three are about one team, the others about a league. A
// transaction is a trade, a signing or a release.
enum eLeagueNewsTopic {
    LEAGUE_NEWS_TEAM_TRANSACTIONS,
    LEAGUE_NEWS_TEAM_INJURIES,
    LEAGUE_NEWS_TEAM_SUSPENSIONS,
    LEAGUE_NEWS_TRANSACTIONS,
    LEAGUE_NEWS_INJURIES,
    LEAGUE_NEWS_SUSPENSIONS,
    LEAGUE_NEWS_ALL_STARS,
    LEAGUE_NEWS_CY_YOUNG,
    LEAGUE_NEWS_MVP
};

// How the pitcher took a visit of his manager.
enum eMoundVisit { MOUND_VISIT_NO_EFFECT, MOUND_VISIT_POSITIVE, MOUND_VISIT_NEGATIVE };

// The choices made in the menus, read by the next screen. In progress: members are named as the
// screens that use them are matched.
class cFEScreenData {
public:
    cFEScreenData();
    ~cFEScreenData() {}

    // Puts every choice back to nothing picked.
    void SetToDefaults();

    void ResetCalendarMonth();
    void SetCalendarMonth(int month, int square, int monthIndex);
    void GetCalendarMonth(int* month, int* square, int* monthIndex);

    void ResetPlayoffSeries();
    void SetPlayoffSeries(int round, int place, int league);
    void GetPlayoffSeries(int* round, int* place, int* league);

    void SetTeamLevel(int level);
    // The club of the user's organization at that level.
    int GetLevelTeam();

    void ResetRightBarPage();

    // Whether the user has been to the inbox since its newest message, and the day of that message.
    void SetInboxRead(int isRead, int day);

    // Remembers an email of the inbox: its row there, and the folder and place it was picked from.
    void SetEmail(DatabaseCompactRow email, int row, int folder, int place)
    {
        mEmail = email;
        mEmailRow = row;
        mEmailFolder = folder;
        mEmailPlace = place;
    }
    void GetEmail(DatabaseCompactRow* email, int* row, int* folder, int* place)
    {
        *email = mEmail;
        *row = mEmailRow;
        *folder = mEmailFolder;
        *place = mEmailPlace;
    }
    int DeletesEmail() const { return mDeletesEmail; }
    void SetDeletesEmail(int deletes) { mDeletesEmail = deletes; }

    void SetPlayerInfoPage(int page);
    void SetCardAccess(int action, int sections, int c, const unsigned short* fileName)
    {
        mCardAction = action;
        mCardSections = sections;
        mUnk4CC = c;
        mCardFileName = fileName;
    }
    // Tells SAVELEAGUE what to do.
    void SetSave(int action, int sections, const unsigned short* fileName)
    {
        mSaveAction = action;
        mSaveSections = sections;
        mSaveFileName = fileName;
    }
    int GetPlayerInfoPage();
    void SetLeagueNews(int topic, int team);
    void GetLeagueNews(int* topic, int* team);
    void SetLeagueLeaders(int areBatters, int stat);
    void GetLeagueLeaders(int* areBatters, int* stat);
    void ResetTicker();

    // The trade or transaction being put together.
    void SetLinkRow(const DatabaseLinkRow* row);
    DatabaseLinkRow* GetLinkRow();

    // A list of up to 25 values; the rest of it is cleared.
    void SetValueList(const int* values, int count);

    // Remembers the season's current day as the day to show.
    void SetDayToCurrent();
    int GetDay() const;
    void SetDecisionDayToCurrent();
    int GetDecisionDay() const;
    int GetGamesToPlay() const { return mGamesToPlay; }

    void ClearSeasonEndsShown()
    {
        mWasSeasonEndShown = 0;
        mWasPlayoffsStartShown = 0;
        mWasPlayoffsEndShown = 0;
        mWasSpringTrainingEndShown = 0;
    }

    // Values one screen leaves for the next.
    void SetEmailPlayer(int player) { mEmailPlayer = player; }
    void SetFantasyDraftMode(int value) { mFantasyDraftMode = value; }
    void SetStaffDraftMode(int value) { mStaffDraftMode = value; }
    void SetReturnsToProfiles(int returns, int pad)
    {
        mReturnsToProfiles = returns;
        mProfilesPad = pad;
    }
    void SetStealBatter(int batter) { mStealBatter = batter; }
    void SetShowsGameStats(int shows) { mShowsGameStats = shows; }
    // The home games of the day that the user plans a promotion for; the second one is -1 when there
    // is none.
    void GetPromotionGames(int* game, int* secondGame)
    {
        *game = mPromotionGame;
        *secondGame = mPromotionSecondGame;
    }
    void SetPitcherHand(int hand) { mPitcherHand = hand; }

    int mCalendarMonth;           // 0x000 where the calendar was left: the month,
    int mCalendarSquare;          // the square that was lit up,
    int mCalendarMonthIndex;      // and the month's place in the list of months
    PackedCalendarDate mDate;     // 0x00C
    int mRightBarPage;            // 0x010 the page that FRIGHTBAR opens on
    int mPlayoffRound;            // 0x014 the series that is lit up in the playoff tree: its round,
    int mPlayoffPlace;            // its place in the round
    int mPlayoffLeague;           // and its league
    int mTickerX;     // 0x020 where the line of FTICKER was, and what it told
    int mTickerTopic;
    unsigned int mContractPlayer; // who FPLAYERCONTRACT makes an offer
    unsigned int mContractStaff;  // and whom FSTAFFCONTRACT, for which job
    int mContractPosition;
    int mIsContractFromStaff; // 0x034 the contract was opened from the list of the staff
    int mUnk038;
    DatabaseCompactRow mEmail; // 0x03C, the email that EMAILITEM shows
    int mEmailRow;             // its row in the inbox
    int mEmailFolder;          // the folder it was opened from, an eFEEmailFolder
    int mEmailPlace;           // and its place in that folder
    int mDeletesEmail;         // the user asked to delete it: the inbox does that
    int mIsInboxRead;          // 0x064 the user has been to the inbox since its newest message
    int mInboxReadDay;         // and the day of that message
    int mUnk06C;
    int mEmailPlayer;          // 0x070 the player an email is about
    int mPlayerInfoPage;       // 0x074 the page that the bar with a player's information opens on
    int mUnk078;
    int mLeagueNewsTopic;      // 0x07C what the league news open on: a topic
    int mLeagueNewsTeam;       // and a team
    int mLeadersAreBatters;    // 0x084 what the league leaders open on: batters or pitchers,
    int mLeadersStat;          // and one of their statistics
    DatabaseLinkRow mLinkRow;     // 0x08C
    int mOfferedTeam; // 0x0B8 the club that offers the manager a job
    int mIsFired;     // the manager lost the job
    cPickListOf<int, 250> mPickList; // 0x0C0
    int mUnk4C0;
    int mCardAction;              // 0x4C4 what SAVESYS does, one of cFECardAccess's
    int mCardSections;            // with which parts of the database
    int mUnk4CC;
    const unsigned short* mCardFileName; // 0x4D0 and which file
    int mSaveAction;              // 0x4D4 what SAVELEAGUE does, one of cFECardAccess's
    int mSaveSections;            // 0x4D8 with which parts of the database
    const unsigned short* mSaveFileName;
    DatabaseStoredRow* mUnk4E0;
    int mUnk4E4;
    int mUnk4E8;
    int mUnk4EC;
    int mUnk4F0;
    int mEditedPlayer;            // 0x4F4 the player that CREATEAPLAYER changes
    int mUnk4F8;
    int mUnk4FC;
    int mUnk500;
    unsigned int mBudgetTeam;     // 0x504 the last team of the list of players with their contracts
    int mBudgetSortColumn;        // 0x508 the column that list is sorted by
    bool mBudgetSortDescending;   // 0x50C
    int mWasSeasonEndShown;
    int mWasPlayoffsStartShown;
    int mWasPlayoffsEndShown;
    int mWasSpringTrainingEndShown;
    int mUnk520;
    int mUnk524;
    int mUnk528;
    int mUnk52C;
    int mUnk530;
    int mUnk534;
    int mUnk538;
    int mUnk53C;
    int mUnk540;
    int mUnk544;
    int mUnk548;
    int mUnk54C;
    int mUnk550;
    int mUnk554;
    int mUnk558;
    int mUnk55C;
    int mUnk560;
    int mUnk564;
    int mController;              // 0x568 the controller that opened what is shown, a menu or a
                                  //       replay, or -1 for any
    int mBattingLineupSide;       // 0x56C with FE_STAMP_ROSTER_INVALID: the side whose lineup has to be
                                  //       changed, for the menu of the side at bat
    int mFieldingLineupSide;      // 0x570 the same for the menu of the side in the field
    int mUnk574;
    int mUnk578;
    int mUnk57C;
    int mFantasyDraftMode;
    int mFantasyDraftOrder;
    int mStaffDraftMode;
    int mStaffDraftOrder;
    int mUnk590;
    int mUnk594;
    int mValueListCount;          // 0x598
    int mValueList[25];
    int mTeamLevel;               // 0x600 which of the user's clubs is shown, from the major leagues down
    int mUnk604;
    int mUnk608;
    int mUnk60C;
    int mUnk610;
    int mReturnsToProfiles;       // 0x614 the user has gone to load a profile: USERPROFILES uses it
    int mProfilesPad;             // when it is back, for this controller
    int mMoundVisit;              // 0x61C what the overlay of a mound visit tells, an eMoundVisit
    int mPlayerToReplace;         // 0x620 on LINEUPPINCHHITTER, or 0
    int mIsStealOrdered;          // 0x624 FSIMPERATBAT: the user has told a runner to steal
    int mStealBatter;             // 0x628 and who was at bat then
    unsigned short* mSimText;     // 0x62C what has happened in FSIMPERATBAT's game, while another
                                  //       screen is up
    int mFreeAgentRound; // 0x630 of offers
    int mOffseasonStep; // 0x634 how many rows of the off-season's menu are done
    int mIsRetirement;  // 0x638 the screen of the players who retire is up
    int mGamesToPlay;   // 0x63C how many games of the day are still to be played or simulated
    int mDay;                     // 0x640 day of the season to show
    int mDecisionDay;             // 0x644 the day that the franchise menu showed last
    int mShowsGameStats;          // 0x648 players are shown with their game that is set up or simulated
    int mStadiumUpgrade;          // 0x64C the part of the ballpark to build up
    int mPromotionGame;           // 0x650 the home game that CSPROMOTIONS plans for,
    int mPromotionSecondGame;     // 0x654 and the second one of that day or -1
    int mUnk658;
    int mPitcherHand;             // 0x65C which hand the pitchers of the batting game throw with
    int mUnk660;
    int mExpiredLevel;            // 0x664 the level of the club in the list of ended contracts
    int mPayrollLevel;            // 0x668 the same in the list of all contracts
};

// The front end's one block of shared settings, and what it knows about the game that is on.
class cFESettings {
public:
    cFESettings();
    virtual ~cFESettings() {}

    // The one block, created on first use.
    static cFESettings* Get();
    cFEScreenData* GetData() { return &mData; }
    void Reset();

    int GetStamp() const { return mStamp; }

    // The teams of the majors and minors, the two leagues and the two special teams, in the order
    // of the team list.
    void LookUpTeams();
    static unsigned int GetTeamKey(int team);
    static int GetTeamID(int team);
    // The place in the team list of a team's key; 0 when it is not there.
    static int FindTeam(unsigned int key);

    // Whether the next screen has all of these cFEStampFlags.
    bool HasStampFlags(int flags) const { return (mStampFlags & flags) == flags; }

    // What kind of game the front end is showing: the game being played once one is on, otherwise
    // the one the menus set up.
    bool IsPlayNow();
    bool IsExhibition();
    bool IsDynasty();
    bool IsOwner();
    bool IsFranchise();
    bool IsTournament();
    bool IsScenario();
    bool IsHomeRunDerby();
    bool IsPitcherShowdown();
    bool IsTimedMiniGame()
    {
        bool timed = false;
        if (GetStamp() == FE_STAMP_MINIGAME_BATTING || GetStamp() == FE_STAMP_MINIGAME_PITCHING)
            timed = true;
        return timed;
    }
    bool IsMiniGame();
    bool IsBatterPitcherDuel();
    bool IsManagerMode();
    bool IsNetworkGame();

    void SetForcedManagerShare(float share) { mForcedManagerShare = share; }

    static unsigned int GetDefaultTeamKey();
    // The team the user plays with.
    static unsigned int GetUserTeamKey();
    static unsigned int GetDefaultHomeTeamKey();
    static unsigned int GetDefaultAwayTeamKey();

    int mStamp;           // 0x0 version of the next screen (cFESetStamp's choices)
    int mStampFlags;      // 0x4 how the next screen behaves (cFEStampFlags' choices)
    cFEScreenData mData;  // 0x8
    // What the programmers' menu sets.
    bool mGoesToOffseason; // 0x674 a franchise goes from any day straight to the offseason
    int mTestMovie;        // 0x678 the film of a celebration to show, counted from 0, or -1
    unsigned int mTeamKey; // 0x67C and the club that celebrates in it
    float mForcedManagerShare;    // 0x680 how well the manager does, 0 to 1, while
    bool mIsManagerShareForced;   // 0x684 this is on
    cFESeries mSeries;     // 0x688
    int mPlayoffStatus;
    int mPlayoffTeam;

    void SetSeries(cFESeries series) { mSeries = series; }
    void SetPlayoffStatus(int a, int b)
    {
        mPlayoffStatus = a;
        mPlayoffTeam = b;
    }
};

#endif
