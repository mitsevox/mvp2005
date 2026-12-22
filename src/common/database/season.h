// season.h: the season of the franchise modes: the days that are played one by one, the offseason
// with its draft and free agents, and everything the league keeps in between. The path and the
// names are ours (evidence.tsv).
#ifndef COMMON_DATABASE_SEASON_H
#define COMMON_DATABASE_SEASON_H

#include "common/animation/animactor.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaserows.h"
#include "common/database/gamesettings.h"
#include "common/database/picklist.h"
#include "common/database/standings.h"
#include "gamelib/corelib/hashtable.h"

struct cSeasonAwards;

// Whether day is the last one of its month in one of the calendar's schedules.
extern "C" int fn_8056AA08(cSeasonCalendar* calendar, int day, int schedule);
// The round of a level's playoffs that is played now, or -1 in the regular season.
extern "C" int fn_8057CE00(int level);

// The awards of a season. A league gives each one, but the all-star game's, to a player of its own.
enum eAward {
    AWARD_MVP,
    AWARD_CY_YOUNG,
    AWARD_RELIEVER,
    AWARD_ROOKIE,
    AWARD_ALL_STAR_GAME,
    AWARD_GOLD_GLOVE_P = 8,
    AWARD_GOLD_GLOVE_OF = 14,
    AWARD_SILVER_SLUGGER_P,
    AWARD_SILVER_SLUGGER_DH,
    AWARD_SILVER_SLUGGER_C,
    AWARD_SILVER_SLUGGER_OF = 22
};

// The honors an organization collects over the years.
enum eHonor {
    HONOR_WORLD_SERIES,
    HONOR_LEAGUE_SERIES,
    HONOR_DIVISION_SERIES,
    HONOR_AAA_TITLE,
    HONOR_AA_TITLE,
    HONOR_A_TITLE,
    HONOR_MVP,
    HONOR_CY_YOUNG,
    HONOR_ROOKIE,
    HONOR_RELIEVER,
    HONOR_ALL_STAR_MVP,
    HONOR_SILVER_SLUGGER,
    HONOR_GOLD_GLOVE
};

// Which mode the season belongs to.
enum eSeasonKind {
    SEASON_DYNASTY,
    SEASON_OWNER,
    SEASON_UNK2,
    SEASON_NONE
};

// Which part of the year it is.
enum eSeasonPhase {
    SEASON_PHASE_NONE,
    SEASON_PHASE_OFFSEASON,
    SEASON_PHASE_REGULAR,
    SEASON_PHASE_PLAYOFFS,
    SEASON_PHASE_SPRING_TRAINING,
    SEASON_PHASE_AFTER_SPRING_TRAINING
};

// Whether days are being played. A season that has stopped waits for an answer from the player.
enum eSeasonState {
    SEASON_IDLE,
    SEASON_RUNNING,
    SEASON_STOPPED
};

// What is done next when days are being played.
enum eSeasonStep {
    SEASON_STEP_START_DAY,
    SEASON_STEP_ROSTER_MOVES,
    SEASON_STEP_OFFSEASON,
    SEASON_STEP_GAME
};

// Why the season stopped. The ones named by number are unknown.
enum eSeasonStop {
    SEASON_STOP_NONE,
    SEASON_STOP_TRADE_OFFER,
    SEASON_STOP_INJURY,
    SEASON_STOP_PLAYER_HEALED,
    SEASON_STOP_DISABLED_LIST,
    SEASON_STOP_ALL_STARS,
    SEASON_STOP_TRADE_DEADLINE,
    SEASON_STOP_TARGET_DAY,
    SEASON_STOP_END_OF_REGULAR_SEASON,
    SEASON_STOP_END_OF_PLAYOFFS,
    SEASON_STOP_SPRING_TRAINING,
    SEASON_STOP_END_OF_SPRING_TRAINING,
    SEASON_STOP_REGULAR_SEASON,
    SEASON_STOP_RAINOUT,
    SEASON_STOP_RETIREMENTS,
    SEASON_STOP_DRAFT,
    SEASON_STOP_USER_PICK,
    SEASON_STOP_DRAFT_DONE,
    SEASON_STOP_UNK18,
    SEASON_STOP_FREE_AGENTS,
    SEASON_STOP_STAFF,
    SEASON_STOP_OWNER_NEWS
};

// The divisions whose clubs are ranked, a bit for each.
enum {
    RANK_MAJORS = 0x3F
};

// The part of an organization's year that has been played, when a club's fans judge a game.
enum eSeasonPart {
    SEASON_PART_EARLY,
    SEASON_PART_MIDDLE,
    SEASON_PART_LATE
};

// The points one team's owner has been awarded in the season. In progress.
struct cSeasonTeamPoints {
    struct Entry {
        int mUnk0;
        char mUnk4;
        int mUnk8;
    };

    int mUnk000;
    int mUnk004;
    int mUnk008;
    int mUnk00C;
    Entry mEntries[104]; // 0x10
    int mUnk4F0;
};

// The points of the season's owners.
struct cSeasonPoints {
    cSeasonPoints();

    int mUnk0;
    cSeasonTeamPoints mTeams[4]; // 0x4
};

// The season's days: which are played, and when a month or a round starts. In progress.
class cSeasonCalendar {
public:
    cSeasonCalendar(cDatabaseTableManager* manager);

private:
    char mPad00[0x30];
};

// The season's schedule of games for the four levels. In progress.
class cSeasonSchedule {
public:
    cSeasonSchedule();
    ~cSeasonSchedule();

private:
    char mPad00[0x38];
};

// Plays a game without showing it. In progress.
class cGameSimulator {
public:
    cGameSimulator();
    ~cGameSimulator();

    char mPad00[8];
    cBackend* mBackend; // 0x08 the scorekeeper of the game being played
    int mPad0C;
    int mActive;        // 0x10 a game is being played
    char mPad14[0x108];
};

// What a day of roster moves came to.
enum eRosterMovesResult {
    ROSTER_MOVES_DONE,
    ROSTER_MOVES_RUNNING,
    ROSTER_MOVES_PLAYER_HEALED = 3, // one of the user's players is fit again
    ROSTER_MOVES_STAY_OVER,         // and one may leave the disabled list
    ROSTER_MOVES_TRADE_OFFER
};

// The moves the clubs make every day: trades, injuries that heal, and the disabled lists. In
// progress.
class cRosterMoves {
public:
    cRosterMoves();
    ~cRosterMoves();

    int mStage;                  // 0x00
    int mResult;                 // 0x04 an eRosterMovesResult
    unsigned int mListedPlayer;  // 0x08 the player who may leave a disabled list
    unsigned int mListedTeam;    // 0x0C that player's club
    int mDisabledList;           // 0x10 the list
    char mPad14[8];
};

// How good each of the clubs is at four things. In progress.
class cTeamStrengths {
public:
    cTeamStrengths();

private:
    float mStrengths[126][4];
};

// What a player asks for when he signs. In progress.
class cPlayerDemands {
public:
    cPlayerDemands();

private:
    char mPad00[0x20];
};

// What a manager or a coach asks for. In progress.
class cStaffDemands {
public:
    cStaffDemands();

private:
    char mPad00[0x10];
};

// Which recorded name the announcers say for a player. In progress.
class cAudioNames {
public:
    cAudioNames();
    ~cAudioNames();

private:
    char mPad00[0x18];
};

// Six entries of unknown use. In progress: only the size of the whole is known.
class Unk80353BF8 {
public:
    struct Entry {
        Entry() {}

        char mPad000[0x634];
    };

private:
    Entry mEntries[6];
    int mUnk2538;
};

// Unknown use. In progress.
class Unk80548934 {
public:
    Unk80548934();
    virtual ~Unk80548934();

private:
    char mPad0000[0x3FD4];
};

// The players of the year and the other awards. In progress.
struct cSeasonAwards {
    cSeasonAwards() {}

    virtual ~cSeasonAwards() {}

    char mPad00[0x30];
};

// The draft of new players, of the whole league (a fantasy draft) or of the staff. In progress.
class cPlayerDraft {
public:
    cPlayerDraft();
    virtual ~cPlayerDraft();

    cPlayerList<3250> mPlayers;  // 0x00000 who can be picked
    cTeamList<130> mTurns;       // 0x032E0 the clubs, in the order they pick
    cPickListOf<int, 40> mStaffTurns; // 0x03500 the organizations, in the order they pick staff
    char mPad35B8[0xD238];
    int mIsFantasy;              // 0x107F0 the whole league is drafted
    int mIsStaff;                // 0x107F4 the staff is drafted
    int mPickMode;               // 0x107F8 how the user takes part in the fantasy draft, 0 for not at all
    int mStaffPickMode;          // 0x107FC and in the draft of the staff
    char mPad10800[0x352C];
};

// How far the offseason is.
enum eOffseasonStage {
    OFFSEASON_PREPARE,
    OFFSEASON_RETIREMENTS,
    OFFSEASON_DRAFT_ORDER,
    OFFSEASON_DRAFT,
    OFFSEASON_DRAFT_DONE,
    OFFSEASON_UNK5,
    OFFSEASON_FREE_AGENTS,
    OFFSEASON_STAFF,
    OFFSEASON_UNK8,
    OFFSEASON_DONE,
    OFFSEASON_START
};

// The three ways a draft goes round. A random one needs the user's club first.
enum eDraftOrder {
    DRAFT_SNAKE,
    DRAFT_STRAIGHT,
    DRAFT_RANDOM
};

// The offseason: the draft, the free agents and the new staff. In progress.
class cOffseason {
public:
    cOffseason();
    ~cOffseason();

    int IsFantasyDraft() const { return mDraft && mDraft->mIsFantasy == 1; }

    int mUnk00;
    void* mPlayerGenerator;     // 0x04
    cPlayerDraft* mDraft;       // 0x08
    int mUnk0C;
    int mStage;                 // 0x10 an eOffseasonStage
    int mUnk14;
    int mUnk18;
    unsigned int mBidders;      // 0x1C the clubs that still bid for free agents, a bit for each
    int mUserPasses;            // 0x20
    cPlayerList<3250> mPlayers; // 0x24
    char mPad3304[0xF0];
};

// The clubs of a set with a value for each, best first.
struct cTeamRanking {
    cTeamRanking(unsigned int teams);
    ~cTeamRanking();

    cTeamList<130> mTeams;
    float mValues[126]; // 0x220
};

// What a club's owner asks for in a season. In progress.
class cTeamGoals {
public:
    cTeamGoals(unsigned int team, cDatabaseTableManager* manager);
    virtual ~cTeamGoals() {}

    // Starts the goals over, the three long ones too unless keepLong is set.
    void Reset(int keepLong);

    unsigned int mTeam;
    cDatabaseTableManager* mManager; // 0x4
};

// One series of the playoffs. In progress.
class cPlayoffSeries {
public:
    cPlayoffSeries();

private:
    char mPad00[0x28];
};

// The objects the season works with, made when a season is played and deleted with it.
struct cSeasonData {
    cSeasonData();
    ~cSeasonData();

    void Create(cDatabaseTableManager* manager, cSeasonCalendar* calendar);
    void Delete();

    cStandings* mMajorLeagueStandings; // 0x00
    cStandings* mTripleAStandings;     // 0x04
    cStandings* mDoubleAStandings;     // 0x08
    cStandings* mSingleAStandings;     // 0x0C
    cPlayerDemands* mPlayerDemands;    // 0x10
    cStaffDemands* mStaffDemands;      // 0x14
    Unk80353BF8* mUnk18;               // 0x18
    cSeasonSchedule* mSchedule;        // 0x1C
    cGameSimulator* mSimulator;        // 0x20
    cRosterMoves* mRosterMoves;        // 0x24
    cTeamStrengths* mStrengths;        // 0x28
    Unk80548934* mUnk2C;               // 0x2C
    cSeasonAwards* mAwards;            // 0x30
    cAudioNames* mAudioNames;          // 0x34
    cSeasonPoints* mPoints;            // 0x38
    int mIsSimulated;                  // 0x3C the simulator played the last game
};

// A game that the schedule has moved to another day.
struct cMovedGame {
    void Reset()
    {
        mGame = -1;
        mNewGame = -1;
        mLevel = kTeamLevelCount;
        mDay = -1;
        mTime = -1;
        mHome = 0;
        mAway = 0;
    }

    int mGame;    // 0x00 its place in the schedule
    int mNewGame; // 0x04 and its new one
    int mLevel;   // 0x08 a DatabaseTeamLevel
    int mDay;     // 0x0C
    int mTime;    // 0x10
    int mHome;    // 0x14
    int mAway;    // 0x18
};

// The season being played.
class cSeason : public cAnimClient {
public:
    // What a season starts with, a bit for each.
    enum {
        START_RELOAD = 0x1,       // the rosters are read again
        START_UNK4 = 0x4,
        START_DRAFT_SNAKE = 0x8,  // the three ways the fantasy draft goes round
        START_DRAFT_STRAIGHT = 0x10,
        START_DRAFT_RANDOM = 0x20
    };

    cSeason();
    virtual ~cSeason();
    // Goes on with the season for one frame.
    virtual void ClientSlot5();
    virtual void Update() {}

    static cSeason* Get() { return sSeason; }
    static void Create();
    static void Destroy()
    {
        delete sSeason;
        sSeason = 0;
    }

    cSeasonAwards* GetAwards() const { return mData.mAwards; }
    cSeasonPoints* GetPoints() const { return mData.mPoints; }

    // Make and delete what the season works with.
    void CreateData();
    void DeleteData();

    // The draft and the offseason, for the menus.
    void DraftPlayer(unsigned int player);
    int SignPlayer(unsigned int player, float salary, int years, int isUser);
    cPlayerDraft* GetDraft() const;
    cPickList<int>* GetDraftPlayers();
    cPickList<int>* GetDraftTurns();
    cPickList<int>* GetStaffDraftTurns();
    int IsOffseason() const;
    void PassOnFreeAgents();
    int GetOffseasonStage() const;
    int IsFantasyDraft() const;
    int GetAwardValue(unsigned int player, int unk1, int unk2, int unk3);

    static void RankTeams(unsigned int teams, int byPayroll);

    // Whether a part of the year has just ended.
    int IsRegularSeasonOver();
    int ArePlayoffsOver();
    int IsSpringTrainingOver();
    int IsScheduleOver();

    // Go from one part of the year to the next.
    void Start(int kind, int flags, int fantasyDraftMode, int staffDraftMode);
    void StartDrafts(int flags, int fantasyDraftMode, int staffDraftMode);
    void End(int giveAwards);
    void SetUserOrganization(unsigned int organization);
    int GetAudioID(const char* name);
    void SetKind(int kind);
    void StartRegularSeason(int kind);
    void StartSpringTraining(int kind);
    void EndRegularSeason(int kind);
    void EndPlayoffs(int kind);
    void FillRosters();
    void StartOffseason(int kind);
    void EndOffseason();
    void LeaveOffseason();
    void ClearPlayerFlags();
    void ResetStaffRatings();
    void RemoveManagers();

    // Play days.
    void Play();
    void PlayToDay(int day);
    void Stop();
    int Resume(int isUser);
    int IsReadyToPlay() const;

    // The day that is played next.
    int GetCurrentDay() const;
    // The day that is played now.
    int GetDay() const { return mDay; }
    int IsLastDayOfMonth(int day) const { return fn_8056AA08(mCalendar, day, 0); }
    bool IsSpringTraining() const;
    bool IsRegularSeason() const;
    int IsPlayoffs() const;
    int GetPlayoffRound() const;
    int IsTradeDeadlineOver() const;

    // What the season stopped for.
    unsigned int GetHealedPlayer() const;
    int GetHealedInjury() const;
    unsigned int GetPlayer() const;
    unsigned int GetListedPlayer() const;
    unsigned int GetListedTeam() const;
    int GetDisabledList() const;

    // Whether the clubs' rosters are good enough to play with. Otherwise, the club that is not and
    // what is wrong.
    int CheckUserRosters(unsigned int* team, int* problem);
    int CheckAllRosters(unsigned int* team, int* problem);
    int CheckRosters();

    // The game that is played next.
    void SetUpUserGame(int level, int isSimulated, int hasFanInterest);
    void ShowSimulatedGame();
    int SimulatePlay();
    int SimulateTo(int inning, int unk1, int unk2);
    cBackend* ChooseFavorite();
    void SimulateRest();
    void FinishGame();
    void RecordUserGame();

    float GetStrengthDifference(unsigned int team, int isAway);
    float GetTeamStrength(unsigned int team);
    float GetStarterRating(unsigned int team);
    int GetFanInterest(int game, unsigned int team);
    int GetSeasonPart(int game, unsigned int team);

    // The standings of a level, up to date.
    cStandings* GetStandings(int level);
    cStandings* GetMajorLeagueStandings();
    cStandings* GetTripleAStandings();
    cStandings* GetDoubleAStandings();
    cStandings* GetSingleAStandings();

    void Unk800A3DF4();
    void Load(char* buffer, unsigned int size, unsigned int sections, int unk);
    void ResetCalendar();

private:
    void AfterLoad();
    void StartDay();
    void EndDay();
    void SetKindFromSections(unsigned int sections);
    void UpdatePhase();
    void StartNextPhase();
    int AreAllSchedulesOver();
    int IsUserGame(int level);
    int SetUpGame(int level, int isSimulated, int hasFanInterest);
    void PlayNextGame();
    void SetInnings();
    void Reset();
    void NoteInjuries(int (*isHurt)[2]);
    void ReportInjuries(int (*wasHurt)[2]);
    int CheckOrganizations(int checkUser, int unk, unsigned int* team, int* problem);
    int CheckTeam(unsigned int team);
    void SetVisitorStrength();
    void CalculateHomeWinningPercentage();
    void SetAttendance();
    void SetFanInterest();
    void SetBullpenRest();
    void SetNextVisitor();
    void SetStreaks();
    void AdvancePayrolls();
    void CountAwards(int isEndOfYear);
    void CountAward(cDatabaseTableManager* manager, int honor, unsigned int team);

    static cSeason* sSeason;

public:
    cOffseason* mOffseason;       // 0x24
    cSeasonCalendar* mCalendar;   // 0x28
    cSeasonData mData;            // 0x2C
    int mKind;                    // 0x6C an eSeasonKind
    int mPhase;                   // 0x70 an eSeasonPhase
    int mState;                   // 0x74 an eSeasonState
    int mStep;                    // 0x78 an eSeasonStep
    int mPreviousStep;            // 0x7C
    int mStop;                    // 0x80 an eSeasonStop
    int mDay;                     // 0x84 the day that is played now
    int mTime;                    // 0x88 and the time of its next game
    int mFirstDay;                // 0x8C
    int mTargetDay;               // 0x90 the day to play up to, or -1
    int mTargetTime;              // 0x94
    int mDaysToGo;                // 0x98 days without a game to pass before the next one
    int mIsStrengthForced;        // 0x9C every club is as strong as the next number says
    float mForcedStrength;        // 0xA0
    unsigned int mPlayer;         // 0xA4 the player the season stopped for
    DatabaseLinkRow mLinkRow;     // 0xA8
    int mIsFantasyDraftPending;   // 0xD4 the fantasy draft waits for the user to choose a club
    int mIsStaffDraftPending;     // 0xD8 the same for the draft of the staff
    int mUnkDC;                   // 0xDC
    int mUnkE0;                   // 0xE0
    int mUnkE4;                   // 0xE4
    int mWasDeadlineShown;        // 0xE8 the season has stopped for the trade deadline
    cMovedGame mMovedGame;        // 0xEC
};

#endif
