// season.h: the season of the franchise modes: the days that are played one by one, the offseason
// with its draft and free agents, and everything the league keeps in between. The path and the
// names are ours (evidence.tsv).
#ifndef COMMON_DATABASE_SEASON_H
#define COMMON_DATABASE_SEASON_H

#include "common/animation/animactor.h"
#include "common/database/awards.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaserows.h"
#include "common/database/draft.h"
#include "common/database/freeagents.h"
#include "common/database/gamesettings.h"
#include "common/database/picklist.h"
#include "common/database/playerprogress.h"
#include "common/database/playoffs.h"
#include "common/database/seasoncalendar.h"
#include "common/database/standings.h"
#include "common/database/teamgoals.h"
#include "common/database/tradeteam.h"
#include "gamelib/corelib/hashtable.h"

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
    SEASON_MANAGER, // the season that manager mode is played in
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

// Why the season stopped.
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
    SEASON_STOP_CONTRACTS,
    SEASON_STOP_FREE_AGENTS,
    SEASON_STOP_STAFF,
    SEASON_STOP_OWNER_NEWS
};

// What the user's players do in spring training, as the list of results has it. A result of the first kind
// counts as one of the batters' game, but no screen writes one.
enum { MINIGAME_UNK6 = 6, MINIGAME_BATTING = 7, MINIGAME_PITCHING = 8, MINIGAME_NONE = 13 };

// The part of an organization's year that has been played, when a club's fans judge a game.
enum eSeasonPart {
    SEASON_PART_EARLY,
    SEASON_PART_MIDDLE,
    SEASON_PART_LATE
};

// The MVP Points that one user's profile has earned with a game, and the goals that gave them.
struct cSeasonProfilePoints {
    // One goal.
    struct Entry {
        int mGoal;   // ePointsGoal, or -1
        char mCount; // how often it was reached
        int mPoints;

        Entry() : mGoal(-1), mCount(0), mPoints(0) {}
    };

    cSeasonProfilePoints() : mIsUsed(0), mDifficulty(0), mGoalCount(0), mUnk00C(0), mTotal(0) {}

    int mIsUsed;
    int mDifficulty;
    unsigned int mGoalCount;
    int mUnk00C; // Only set to 0.
    Entry mGoals[104]; // 0x10
    int mTotal;        // at the lowest difficulty
};

// The MVP Points of a game, by profile. They are kept until the user has seen them.
struct cSeasonPoints {
    enum { NUM_PROFILES = 4 };

    cSeasonPoints();

    // A game on this difficulty gives a profile points.
    void SetDifficulty(int profile, int difficulty);
    // Adds the points of one goal.
    void Add(int profile, int goal, int points);
    void Clear();
    // Drops the profiles that have no points.
    void DropEmpty();
    int CountUsed();
    // The first profile that has some, or -1.
    int FindUsed();
    int GetProfileCount() const { return NUM_PROFILES; }

    int mWasShown; // the user has been told how many there are
    cSeasonProfilePoints mProfiles[NUM_PROFILES]; // 0x4
};

// The season's schedule of games for the four levels. In progress.
class cSeasonSchedule {
public:
    cSeasonSchedule();
    ~cSeasonSchedule();

private:
    char mPad00[0x38];
};

// What the club at bat and the club in the field are told to do in one at bat.
enum eOffensePlay {
    kOffenseSwingAway,
    kOffenseSacrificeBunt,
    kOffenseBuntForHit,
    kOffenseHitAndRun,
    kOffenseRunAndHit,
    kOffenseStealSecond,
    kOffenseStealThird,
    kOffenseStealHome,
    kOffenseDoubleSteal
};

enum eDefensePlay {
    kDefenseNormal,
    kDefensePitchAround,
    kDefenseIntentionalWalk,
    kDefenseHitBatter
};

// What a simulated at bat came to.
enum eSimulatedPlay {
    kPlaySingleToRight,
    kPlaySingleToCenter,
    kPlaySingleToLeft,
    kPlayDoubleToRight,
    kPlayDoubleToCenter,
    kPlayDoubleToLeft,
    kPlayTripleToRight,
    kPlayTripleToCenter,
    kPlayTripleToLeft,
    kPlayHomeRunToRight,
    kPlayHomeRunToCenter,
    kPlayHomeRunToLeft,
    kPlayInfieldSingle,
    kPlayWalk,
    kPlayHitByPitch,
    kPlayIntentionalWalk,
    kPlayStrikeOutSwinging,
    kPlayStrikeOutLooking,
    kPlayPopOutToFirst,
    kPlayPopOutToSecond,
    kPlayPopOutToThird,
    kPlayPopOutToShort,
    kPlayPopOutToCatcher,
    kPlayPopOutToPitcher,
    kPlayGroundOutToFirst,
    kPlayGroundOutToSecond,
    kPlayGroundOutToThird,
    kPlayGroundOutToShort,
    kPlayGroundOutToCatcher,
    kPlayGroundOutToPitcher,
    kPlayFieldersChoiceToFirst,
    kPlayFieldersChoiceToSecond,
    kPlayFieldersChoiceToThird,
    kPlayFieldersChoiceToShort,
    kPlayFieldersChoiceToCatcher,
    kPlayFieldersChoiceToPitcher,
    kPlayFlyOutToRight,
    kPlayFlyOutToCenter,
    kPlayFlyOutToLeft,
    kPlayFoulOutToFirst,
    kPlayFoulOutToThird,
    kPlayFoulOutToCatcher,
    kPlayNone // the batter is still up: only the runners have moved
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
    char mPad14[0x104];
    int mPlay;          // 0x118 an eSimulatedPlay
};

// The simulator's substitutions: it finds somebody to play a position for a club, a pinch hitter for
// the pitcher of the club at bat, or a new pitcher for the club in the field.
int fn_80571F4C(cGameSimulator* simulator, int side, int position);
int fn_80572710(cGameSimulator* simulator);
int fn_80572CB0(cGameSimulator* simulator);

// What keeps a club from playing.
enum eRosterProblem {
    ROSTER_OK,
    ROSTER_TOO_FEW_STARTERS,
    ROSTER_NO_CLOSER,
    ROSTER_TOO_FEW_HITTERS,
    ROSTER_POSITION_OPEN, // a lineup has nobody for one of its positions
    ROSTER_TOO_SMALL,
    ROSTER_DISABLED_TOO_LONG, // somebody may leave the disabled list
    ROSTER_OVER_BUDGET
};

// What a day of roster moves came to.
enum eRosterMovesResult {
    ROSTER_MOVES_DONE,
    ROSTER_MOVES_RUNNING,
    ROSTER_MOVES_PLAYER_HEALED = 3, // one of the user's players is fit again
    ROSTER_MOVES_STAY_OVER,         // and one may leave the disabled list
    ROSTER_MOVES_TRADE_OFFER
};

// The parts of a day's roster moves, in order.
enum eRosterMovesStage {
    ROSTER_MOVES_STAGE_TRADES,
    ROSTER_MOVES_STAGE_RECOVERY,
    ROSTER_MOVES_STAGE_DISABLED_LISTS,
    ROSTER_MOVES_STAGE_OVER
};

// What came of a player's day of recovery.
enum eRecoveryResult {
    RECOVERY_NONE,
    RECOVERY_USER_HEALED,  // one of the user's players is fit again
    RECOVERY_OTHER_HEALED, // or a player of another club
    RECOVERY_OVER          // everybody has had his day
};

// Gives all the players a day of recovery, one player each time.
class cPlayerRecovery {
public:
    cPlayerRecovery();
    ~cPlayerRecovery();

    void Start();
    int Update();

    int mResult;          // 0x00 an eRecoveryResult
    unsigned int mRow;    // 0x04 in the table of players
    unsigned int mNumRows; // 0x08
    unsigned int mUser;   // 0x0C the user's organization
    unsigned int mPlayer; // 0x10 the last player who was healed
    unsigned int mTeam;   // 0x14 that player's club
    int mLevel;           // 0x18 its level
    int mInjury;          // 0x1C the injury that was healed
};

// The moves the clubs make every day: trades, injuries that heal, and the disabled lists.
class cRosterMoves {
public:
    cRosterMoves();
    ~cRosterMoves();

    void Start();
    int Update();
    unsigned int GetHealedPlayer() const;
    int GetHealedInjury() const;

    int mStage;                  // 0x00 an eRosterMovesStage
    int mResult;                 // 0x04 an eRosterMovesResult
    unsigned int mListedPlayer;  // 0x08 the player who may leave a disabled list
    unsigned int mListedTeam;    // 0x0C that player's club
    int mDisabledList;           // 0x10 the list
    cTradeOffers* mTradeOffers;  // 0x14
    cPlayerRecovery* mRecovery;  // 0x18

private:
    int ActivateDisabledPlayers(int forUser, int forOthers);
};

// What each club's home park does to the games that the simulator plays in it (stadium.csv).
class cStadiumFactors {
public:
    enum { kNumTeams = 126 };

    cStadiumFactors();
    float GetHomeRuns(unsigned int team) const;
    float GetHits(unsigned int team) const;
    float GetTriples(unsigned int team) const;
    float GetDoubles(unsigned int team) const;

private:
    // Each is a share that comes on top of the normal number, 0 in a normal park.
    struct Factors {
        float mHomeRuns;  // 0x0
        float mHits;      // 0x4 of every kind
        float mTriples;   // 0x8
        float mDoubles;   // 0xC
    };

    void Load();
    int GetRow(unsigned int team) const;

    Factors mFactors[kNumTeams];
};

// A role that a player is promised. Every level has the same roles, four for the hitters and five for
// the pitchers, and the best role of the majors is 0.
struct cRole {
    cRole(int role) { mRole = role; }

    int mRole;
};

// What a player asks for when he signs, and the least he takes.
class cPlayerDemands {
public:
    cPlayerDemands();

    // Works out what a player asks of a team.
    void Ask(unsigned int team, unsigned int player, float* salary, unsigned int* years, int* role,
             int isAnyLevel, int isForTeam);
    // Whether the player takes a contract.
    int IsAcceptable(unsigned int player, unsigned int team, float salary, unsigned int years, int role,
                     float markup) const;
    // Takes the salaries of the players in Single-A away.
    void ClearSingleASalaries();

    void Clear()
    {
        mSalary = 0.0f;
        mLowestSalary = 0.0f;
        mYears = 0;
        mFewestYears = 0;
        mLowestRole = 0;
        mRole = 0;
    }

    unsigned int mPlayer; // 0x00
    float mSalary;        // 0x04
    float mLowestSalary;  // 0x08
    unsigned int mYears;       // 0x0C
    unsigned int mFewestYears; // 0x10
    unsigned int mMostYears;   // 0x14
    int mLowestRole;      // 0x18
    int mRole;            // 0x1C
};

// What a manager, a coach, a scout or a trainer asks for in a contract.
class cStaffDemands {
public:
    cStaffDemands();

    // Works out what a member of the staff asks for in a job.
    void Ask(unsigned int organization, unsigned int staff, int position, float* salary, unsigned int* years,
             int isUser);
    // Whether he takes a contract.
    int IsAcceptable(unsigned int organization, unsigned int staff, int position, float salary, unsigned int years,
                     float markup) const;

private:
    unsigned int mStaff; // 0x0
    float mSalary;       // 0x4
    float mLowestSalary; // 0x8
    unsigned int mYears; // 0xC
};

// Which recorded name the announcers say for a player. In progress.
class cAudioNames {
public:
    cAudioNames();
    ~cAudioNames();

private:
    char mPad00[0x18];
};

// How far the offseason is.
enum eOffseasonStage {
    OFFSEASON_PREPARE,
    OFFSEASON_RETIREMENTS,
    OFFSEASON_DRAFT_ORDER,
    OFFSEASON_DRAFT,
    OFFSEASON_DRAFT_DONE,
    OFFSEASON_CONTRACTS, // the budgets, and the contracts of the other organizations
    OFFSEASON_FREE_AGENTS,
    OFFSEASON_STAFF,
    OFFSEASON_ROSTERS, // the other organizations put their clubs in order
    OFFSEASON_DONE,
    OFFSEASON_START
};

// A club in the offseason, which decides who stays.
class cOffseasonTeam : public cTradeTeam {
public:
    cOffseasonTeam();

    void Load(unsigned int team, int day);
    void ResignPlayers();

private:
    int mToday;                       // 0x634
    cPickListOf<int, 250> mUnk638;    // 0x638
    ResignTable mResignOdds;          // 0xA38
};

// Whose organizations a step of the offseason is for.
enum eOrganizations {
    ORGANIZATIONS_WITHOUT_USERS,
    ORGANIZATIONS_OF_USERS
};

// The offseason: the draft, the free agents and the new staff.
class cOffseason {
public:
    cOffseason();
    ~cOffseason();

    void Create();
    void Start();
    void ListPlayers(int withUser);
    void PassOnFreeAgents();
    void SignFreeAgents();
    void FillRosters(int withUser);
    int GetMiniGameReward(unsigned int player, int miniGame, int hand, int score) const;
    void Delete();
    cPickList<int>* GetDraftPlayers();
    cPickList<int>* GetDraftTurns();
    cPickList<int>* GetStaffDraftTurns();
    void Update();
    void StartWithDraft();
    void StartFantasyDraft(int order, int pickMode);
    void StartStaffDraft(int order, int pickMode);
    void AssignDynastyStaff();
    void DraftStaff();
    void SignDraftedPlayers(int which);
    void Unk8055440C();
    void ResignPlayers(int which);

    int IsFantasyDraft() const { return mDraft && mDraft->mIsFantasy == 1; }

private:
    // The bits of mBidders. The league has 30 clubs, so EA leaves the last four out.
    enum { kNumClubs = 30, kMaxOrganizationPlayers = 94, kAllBidders = 0x3FFFFFF };

    void ResignOrganization(unsigned int organization, int today);
    void ProgressPlayers();
    void AdvanceContracts();
    void ClearOfferCounts();
    void ClearTradeBlocks();
    void ResetPlayers();
    void Draft();
    void ChooseProspects();
    int CanBeProspect(unsigned int player, int today) const;

public:
    cPlayerProgress* mProgress;         // 0x00
    cPlayerGenerator* mPlayerGenerator; // 0x04
    cPlayerDraft* mDraft;               // 0x08
    cOffseasonTeam* mTeam;              // 0x0C
    int mStage;                         // 0x10 an eOffseasonStage
    unsigned int mOrganization;         // 0x14 whose rosters are put in order next, by row
    int mHasListedPlayers;              // 0x18
    unsigned int mBidders;              // 0x1C the clubs that still bid for free agents, a bit for each
    int mUserPasses;                    // 0x20
    cPlayerList<3250> mPlayers;         // 0x24 the free agents
    float mMoney[kNumClubs];            // 0x3304 what each club can still spend on them
    int mOpenPlaces[kNumClubs];         // 0x337C and how many it can still take
};

// The objects the season works with, made when a season is played and deleted with it.
struct cSeasonData {
    cSeasonData();
    ~cSeasonData();

    void Create(cDatabaseTableManager* manager, cSeasonCalendar* calendar);
    void Delete();
    cSeasonPoints* GetPoints() const { return mPoints; }

    cStandings* mMajorLeagueStandings; // 0x00
    cStandings* mTripleAStandings;     // 0x04
    cStandings* mDoubleAStandings;     // 0x08
    cStandings* mSingleAStandings;     // 0x0C
    cPlayerDemands* mPlayerDemands;    // 0x10
    cStaffDemands* mStaffDemands;      // 0x14
    cTradeTeams* mTradeTeams;          // 0x18
    cSeasonSchedule* mSchedule;        // 0x1C
    cGameSimulator* mSimulator;        // 0x20
    cRosterMoves* mRosterMoves;        // 0x24
    cStadiumFactors* mStadiumFactors;  // 0x28
    cFreeAgentOffers* mOffers;         // 0x2C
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
        START_UNK2 = 0x2,         // always given, and read by nothing
        START_NEW_LEGENDS = 0x4,  // new players take the places of the legends
        START_DRAFT_LISTED = 0x8,  // the three orders of the fantasy draft, see eDraftOrder
        START_DRAFT_RANDOM = 0x10,
        START_DRAFT_USERS_FIRST = 0x20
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
    cSeasonPoints* GetPoints() const { return mData.GetPoints(); }
    cPlayerDemands* GetPlayerDemands() const { return mData.mPlayerDemands; }
    cTradeTeams* GetTradeTeams() const { return mData.mTradeTeams; }
    cStaffDemands* GetStaffDemands() const { return mData.mStaffDemands; }

    // Make and delete what the season works with.
    void CreateData();
    void DeleteData();

    // The draft and the offseason, for the menus.
    int DraftPlayer(unsigned int player);
    int SignPlayer(unsigned int player, float salary, int years, int level);
    cPlayerDraft* GetDraft() const;
    cPickList<int>* GetDraftPlayers();
    cPickList<int>* GetDraftTurns();
    cPickList<int>* GetStaffDraftTurns();
    int IsOffseason() const;
    void PassOnFreeAgents();
    int GetOffseasonStage() const;
    int IsFantasyDraft() const;
    int GetMiniGameReward(unsigned int player, int miniGame, int hand, int score);

    static void RankTeams(unsigned int teams, int byPayroll);

    // Whether a part of the year has just ended.
    int IsRegularSeasonOver();
    int ArePlayoffsOver();
    int IsSpringTrainingOver();
    int IsScheduleOver();

    // Go from one part of the year to the next.
    void Start(int kind, int flags, int fantasyDraftMode, int staffDraftMode, int numGames);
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
    void ReplaceLegends();
    void ResetStaffRatings();
    void RemoveManagers();

    // Play days.
    void Play();
    void PlayToDay(int day);
    void Stop();
    int Resume(int isUser);
    int IsReadyToPlay() const;
    // Goes on as if the season had not stopped.
    void ClearStop()
    {
        mState = SEASON_IDLE;
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
    }

    // The day that is played next.
    int GetCurrentDay() const;
    // The day that is played now.
    int GetDay() const { return mDay; }
    int IsLastDayOfMonth(int day) const { return mCalendar->IsLastDayOfMonth(day, 0); }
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
    int IsUserGame(int level);
    void SetUpUserGame(int level, int isSimulated, int hasFanInterest);
    void ShowSimulatedGame();
    int SimulateHalfInning();
    int SimulateAtBat(int offensePlay, int defensePlay, int userSide);
    cBackend* ChooseFavorite();
    void SetUpSimulator();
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
    DatabaseLinkRow mTradeOffer;  // 0xA8 the trade that another club offers
    int mIsFantasyDraftPending;   // 0xD4 the fantasy draft waits for the user to choose a club
    int mIsStaffDraftPending;     // 0xD8 the same for the draft of the staff
    int mUnkDC;                   // 0xDC
    int mUnkE0;                   // 0xE0
    int mUnkE4;                   // 0xE4
    int mWasDeadlineShown;        // 0xE8 the season has stopped for the trade deadline
    cMovedGame mMovedGame;        // 0xEC
};

#endif
