// season.cpp: the season of the franchise modes: starting it, playing its days, the draft and the
// offseason between two years, and what the menus and the game ask about it. The path and the names
// are ours (evidence.tsv).
#include "common/database/season.h"

#include "common/database/databaseemail.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fesettings.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/synctask.h"
#include "unk/calendar.h"

#include <ctype.h>
#include <string.h>

// The rating of everyone on a club's staff in a dynasty.
static const int DYNASTY_STAFF_RATING = 70;

// Settings of the programmers' menu that force a club's strength, the fans' interest and the rating
// of a starting pitcher.
extern int lbl_8061994C;
extern float lbl_80619950;
extern int lbl_80619954;
extern int lbl_80619958;
extern int lbl_8061995C;
extern float lbl_80619960;

// A strength of 100 is a club that wins every game.
extern const float lbl_805FF3E4;

// How the fans see the opponent.
enum {
    OPPONENT_RIVAL,
    OPPONENT_SAME_LEAGUE,
    OPPONENT_LEAGUE_RIVAL,
    OPPONENT_OTHER_LEAGUE
};

// What keeps a club from playing.
enum {
    ROSTER_TOO_FEW_PITCHERS = 3,
    ROSTER_TOO_SMALL = 5,
    ROSTER_OVER_BUDGET = 7
};

// The days out of a player who does not come back.
enum {
    INJURY_FOR_GOOD = 255
};

// The division of a club that is in none, an all-star club.
enum {
    NO_DIVISION = 25
};

// The parts that the saved file of each kind of season has.
enum {
    DYNASTY_SECTIONS = 0x1101311,
    OWNER_SECTIONS = 0x2131311
};

extern "C" {
// The database's part of a season: the recorded names of new players, the tables of a new year, a
// level's schedule, the game that was just played, and the rows that spring training changes.
void fn_80072ABC(cDatabaseTableManager* manager);
void fn_8007295C(cDatabaseTableManager* manager);
void fn_800766B8(cDatabaseTableManager* manager, int schedule);
void fn_80076758(cDatabaseTableManager* manager, cBackend* game);
void fn_800767DC(cDatabaseTableManager* manager, cBackend* game);
void fn_80077CF8(cDatabaseTableManager* manager);
void fn_80077DAC(cDatabaseTableManager* manager);
void fn_8007C134(cDatabaseTableManager* manager);
int fn_8007C034(cDatabaseTableManager* manager, int kind, unsigned int key);

// A club's games won or lost in a row, whether it may lose a player to an injury, its players of
// each kind, and what is wrong with a player's club (0 for nothing).
int fn_800768E0(cDatabaseTableManager* manager, unsigned int team);
int fn_80078D00(cDatabaseTableManager* manager, unsigned int team);
void fn_80078AE0(cDatabaseTableManager* manager, unsigned int team, int* unk1, int* unk2, int* unk3,
                 int* pitchers);
int fn_8007F3A0(cDatabaseTableManager* manager, unsigned int team);
void fn_8007F330(cDatabaseTableManager* manager, unsigned int team, unsigned int player);
void fn_80078E10(const cDatabaseTableManager* manager, unsigned int home, unsigned int away, int unk3,
                 int* homeLineup, int* awayLineup);

// An organization's payroll, the money it has left, and an amount of money as it is stored.
float fn_80079E74(cDatabaseTableManager* manager, unsigned int organization);
float fn_80079EFC(cDatabaseTableManager* manager, unsigned int organization);
int fn_80079F90(cDatabaseTableManager* manager, float money);

// Go through a club's goals after a game: some after any game, the others after a game of the
// regular season.
void fn_8054F224(cTeamGoals* goals);
void fn_8054F3CC(cTeamGoals* goals);

// Whether two clubs are rivals, and how much the fans care about a game.
int fn_8055B078(cTeamRivals* rivals, unsigned int team, unsigned int opponent);
void* fn_800D6FA0();
int fn_800D7160(void* tuning, int game, int level, int isPlayoffs, int isSpringTraining, unsigned int team,
                int streak, cStandings* standings, int opponentKind);

// The club of a player.
unsigned int fn_80077BC4(cDatabaseTableManager* manager, unsigned int player);
// Whether a team takes part in the all-star game of a day.
int fn_80075CF0(int team, int day);
// The payload field that holds an organization's club at a level.
int fn_80083FC0(int level);

// The fields of the five staff tables that hold a rating.
int fn_80085FB0();
int fn_80085FB8(int index);
int fn_8052DD18();
int fn_8052DD20(int index);
int fn_8053125C();
int fn_80531264(int index);
int fn_8053DDE8();
int fn_8053DDF0(int index);
int fn_80599A64();
int fn_80599A6C(int index);
int fn_8008FCC8(int role);

// Fills list with the free agents, sorted for a position.
void fn_80538368(cPickList<int>* list, int position);

// The draft: what a user's pick comes to (0 for a good one), signing a player, a pick by the club
// itself, the staff, and the clubs that a user has taken over.
int fn_805467E0(cPlayerDraft* draft, unsigned int player);
int fn_80546A24(cPlayerDraft* draft, unsigned int player, float salary, int years, int isUser);
void fn_80546D5C(cPlayerDraft* draft, int unk);
void fn_80546DB4(cPlayerDraft* draft, int unk);
void fn_80547594(cPlayerDraft* draft, int isWholeLeague);
void fn_80547610(cPlayerDraft* draft, int unk1, int unk2);
void fn_8054788C(cPlayerDraft* draft, int kind);
int fn_805481D8(cPlayerDraft* draft);
void fn_805482D4(cPlayerDraft* draft);
void fn_805483C4(cPlayerDraft* draft);

// The steps of the offseason, for the class that is not written yet.
void fn_805536B4(cOffseason* offseason);
void fn_80553754(cOffseason* offseason);
void fn_80553760(cOffseason* offseason, int unk);
void fn_8055395C(cOffseason* offseason);
void fn_80553968(cOffseason* offseason);
void fn_80553C1C(cOffseason* offseason, int withUser);
int fn_80553CA8(cOffseason* offseason, unsigned int player, int unk1, int unk2, int unk3);
void fn_80553DA0(cOffseason* offseason);
cPickList<int>* fn_80553E4C(cOffseason* offseason);
cPickList<int>* fn_80553E54(cOffseason* offseason);
cPickList<int>* fn_80553E60(cOffseason* offseason);
void fn_80553E6C(cOffseason* offseason);
void fn_80554228(cOffseason* offseason);
void fn_80554260(cOffseason* offseason, int order, int mode);
void fn_80554284(cOffseason* offseason, int order, int mode);
void fn_805542A8(cOffseason* offseason);
void fn_805542CC(cOffseason* offseason);
void fn_805542F0(cOffseason* offseason, int unk);
void fn_80554410(cOffseason* offseason, int unk);

// The day's roster moves.
void fn_8054C7D0(cRosterMoves* moves);
int fn_8054C814(cRosterMoves* moves);
unsigned int fn_8054C940(cRosterMoves* moves);
int fn_8054C94C(cRosterMoves* moves);

// The simulator.
void fn_8057001C(cGameSimulator* simulator, cBackend* game);
void fn_805700C0(cGameSimulator* simulator, cBackend* game);
void fn_80570138(cGameSimulator* simulator);
void fn_80570170(cGameSimulator* simulator);
void fn_805701AC(cGameSimulator* simulator);
int fn_805701E4(cGameSimulator* simulator);
void fn_805702CC(cGameSimulator* simulator, int inning, int unk1, int unk2);

// How good a club is at four things.
float fn_80574750(cTeamStrengths* strengths, unsigned int team);
float fn_80574798(cTeamStrengths* strengths, unsigned int team);
float fn_805747E4(cTeamStrengths* strengths, unsigned int team);
float fn_80574830(cTeamStrengths* strengths, unsigned int team);

// A club's place in a ranking, ranking by strength or by payroll, and storing the places.
void fn_8057C9D0(cTeamRanking* ranking, int byStrength);
void fn_8057CAF8(cTeamRanking* ranking);
void fn_8057CBA4(cTeamRanking* ranking);
int fn_8057CCA4(cTeamRanking* ranking, unsigned int team);

// The schedule.
void fn_80564E6C(cSeasonSchedule* schedule);
void fn_80564EB0(cSeasonSchedule* schedule);
void fn_8056503C(cSeasonSchedule* schedule);
void fn_80565090(cSeasonSchedule* schedule);
int fn_805653B4(cSeasonSchedule* schedule, cStandings* majors, cStandings* tripleA, cStandings* doubleA,
                cStandings* singleA);
int fn_80565BFC(cSeasonSchedule* schedule);
int fn_80565FD4(cSeasonSchedule* schedule, unsigned int team, int game);
int fn_80566144(cSeasonSchedule* schedule, int level, int game);
bool fn_80566520(cSeasonSchedule* schedule);
int fn_80566570(cSeasonSchedule* schedule);
bool fn_80566674(cSeasonSchedule* schedule);
int fn_805666E0(cSeasonSchedule* schedule, int day);
int fn_8056681C(cSeasonSchedule* schedule, int day);
void fn_8056808C(cSeasonSchedule* schedule);
int fn_805683AC(cSeasonSchedule* schedule, int game, int level);
int fn_80568464(cSeasonSchedule* schedule, int game, int isHome, int level);
int fn_80569128(cSeasonSchedule* schedule);

// How many games a club is behind the first of its division.
float fn_80574A04(cStandings* standings, int division, unsigned int team);

// The calendar.
int fn_8056A2F8(cSeasonCalendar* calendar, unsigned int game, int unk2, int unk3, int level,
                unsigned int team, int unk6, int unk7, unsigned int opponent, int unk9);
unsigned int fn_8056A5F4(cSeasonCalendar* calendar, int level, int game, unsigned int team);
int fn_8056AC44(cSeasonCalendar* calendar, int game, int level);
int fn_8056B3CC(cSeasonCalendar* calendar, unsigned int team);
void fn_8056B8C0(cSeasonCalendar* calendar, cDatabaseTableManager* manager);

int fn_805421B8(cAudioNames* names, const char* name);
void fn_804EAEE0(cSeasonPoints* points);

// The awards of the season, and who won them.
void fn_8053F79C(cSeasonAwards* awards);
void fn_8053FAD4(cSeasonAwards* awards);
void fn_8053FB70(cSeasonAwards* awards);
unsigned int fn_8053FED8(cSeasonAwards* awards, int award, int league, int place);
void fn_805404C8();

// The organization's year in the owner's hall of fame, a club's part of its games won, and its
// strength in games won.
void fn_80552054(unsigned int team);
float fn_80551A80(unsigned int team, int unk);
float fn_8055248C(unsigned int team);
void fn_805526D4();

// Series of the playoffs: the ones of a round, whether one is over, and who won it.
int fn_805559D4(int round, cPlayoffSeries* series, int count, int level);
int fn_805564DC(cPlayoffSeries* series);
unsigned int fn_8055645C(cPlayoffSeries* series, int* wins);

// Players and rosters: signs an organization's players for the spring, puts its clubs in order with
// the free agents of a list, and one club's lineups after an injury.
void fn_80560B44(unsigned int organization, int day, int unk);
int fn_8055EBAC(unsigned int team, cPickList<int>* freeAgents);
void fn_8055EAFC(unsigned int team);
void fn_80562E34(unsigned int team);
void fn_80563140(unsigned int team, unsigned int player);
void fn_8056350C(unsigned int organization);

float fn_8056FFB0();
void fn_8057FF38(int unk);
int fn_8032A278(int time);
int fn_8032A2CC(int month, int year);
int GregorianWeekday(int month, int day, int year);
}

// Nothing is made before the season is played.
cSeasonData::cSeasonData()
    : mMajorLeagueStandings(0),
      mTripleAStandings(0),
      mDoubleAStandings(0),
      mSingleAStandings(0),
      mPlayerDemands(0),
      mStaffDemands(0),
      mUnk18(0),
      mSchedule(0),
      mSimulator(0),
      mRosterMoves(0),
      mStrengths(0),
      mUnk2C(0),
      mAwards(0),
      mAudioNames(0),
      mPoints(0),
      mIsSimulated(0)
{
}

// Deletes what is left.
cSeasonData::~cSeasonData()
{
    Delete();
}

// Makes everything the season works with, but keeps what is there.
void cSeasonData::Create(cDatabaseTableManager* manager, cSeasonCalendar* calendar)
{
    if (!mMajorLeagueStandings)
        mMajorLeagueStandings = new ((cMemHeap*)0) cMajorLeagueStandings(manager, calendar);
    if (!mTripleAStandings)
        mTripleAStandings = new ((cMemHeap*)0) cTripleAStandings(manager, calendar);
    if (!mDoubleAStandings)
        mDoubleAStandings = new ((cMemHeap*)0) cDoubleAStandings(manager, calendar);
    if (!mSingleAStandings)
        mSingleAStandings = new ((cMemHeap*)0) cSingleAStandings(manager, calendar);
    if (!mUnk18)
        mUnk18 = new ((cMemHeap*)0) Unk80353BF8;
    if (!mSchedule)
        mSchedule = new ((cMemHeap*)0) cSeasonSchedule;
    if (!mSimulator)
        mSimulator = new ((cMemHeap*)0) cGameSimulator;
    if (!mRosterMoves)
        mRosterMoves = new ((cMemHeap*)0) cRosterMoves;
    if (!mStrengths)
        mStrengths = new ((cMemHeap*)0) cTeamStrengths;
    if (!mUnk2C)
        mUnk2C = new ((cMemHeap*)0) Unk80548934;
    if (!mAwards)
        mAwards = new ((cMemHeap*)0) cSeasonAwards;
    if (!mPlayerDemands)
        mPlayerDemands = new ((cMemHeap*)0) cPlayerDemands;
    if (!mStaffDemands)
        mStaffDemands = new ((cMemHeap*)0) cStaffDemands;
    if (!mAudioNames)
        mAudioNames = new ((cMemHeap*)0) cAudioNames;
    if (!mPoints)
        mPoints = new ((cMemHeap*)0) cSeasonPoints;
    fn_80072ABC(lbl_8061930C);
}

// Stops a game that is being simulated and deletes everything.
void cSeasonData::Delete()
{
    if (mSimulator)
        fn_80570138(mSimulator);
    if (mAudioNames) {
        delete mAudioNames;
        mAudioNames = 0;
    }
    if (mStaffDemands) {
        delete mStaffDemands;
        mStaffDemands = 0;
    }
    if (mPlayerDemands) {
        delete mPlayerDemands;
        mPlayerDemands = 0;
    }
    if (mAwards) {
        delete mAwards;
        mAwards = 0;
    }
    if (mUnk2C) {
        delete mUnk2C;
        mUnk2C = 0;
    }
    if (mStrengths) {
        delete mStrengths;
        mStrengths = 0;
    }
    if (mRosterMoves) {
        delete mRosterMoves;
        mRosterMoves = 0;
    }
    if (mSimulator) {
        delete mSimulator;
        mSimulator = 0;
    }
    if (mSchedule) {
        delete mSchedule;
        mSchedule = 0;
    }
    if (mUnk18) {
        delete mUnk18;
        mUnk18 = 0;
    }
    if (mSingleAStandings) {
        delete mSingleAStandings;
        mSingleAStandings = 0;
    }
    if (mDoubleAStandings) {
        delete mDoubleAStandings;
        mDoubleAStandings = 0;
    }
    if (mTripleAStandings) {
        delete mTripleAStandings;
        mTripleAStandings = 0;
    }
    if (mMajorLeagueStandings) {
        delete mMajorLeagueStandings;
        mMajorLeagueStandings = 0;
    }
    if (mPoints) {
        delete mPoints;
        mPoints = 0;
    }
}

// Becomes the one season, or deletes itself when there is one already.
cSeason::cSeason()
    : cAnimClient(0),
      mOffseason(0),
      mCalendar(0),
      mKind(SEASON_NONE),
      mPhase(SEASON_PHASE_NONE),
      mState(SEASON_IDLE),
      mStep(SEASON_STEP_START_DAY),
      mPreviousStep(SEASON_STEP_START_DAY),
      mStop(SEASON_STOP_NONE),
      mDay(-1),
      mTime(-1),
      mFirstDay(-1),
      mTargetDay(-1),
      mTargetTime(-1),
      mDaysToGo(-1),
      mIsStrengthForced(0),
      mForcedStrength(0.0f),
      mPlayer(0),
      mIsDraftPending(0),
      mIsFantasyDraftPending(0),
      mWasDeadlineShown(0)
{
    if (sSeason) {
        delete this;
    } else {
        sSeason = this;
        mFirstDay = lbl_8061930C->GetPairedRowBoundaryKey();
        if (!mCalendar)
            mCalendar = new ((cMemHeap*)0) cSeasonCalendar(lbl_8061930C);
    }
}

// Deletes the calendar and what the season works with.
cSeason::~cSeason()
{
    mData.Delete();
    if (mCalendar) {
        delete mCalendar;
        mCalendar = 0;
    }
}

// Makes the season when the game starts.
void cSeason::Create()
{
    if (!sSeason)
        new ((cMemHeap*)0) cSeason;
}

// Goes on with the season for one frame: a day starts, the clubs make their moves, the offseason
// takes a step, or a game is simulated. It stops when the user has something to answer.
void cSeason::ClientSlot5()
{
    if (mState != SEASON_RUNNING)
        return;
    SYNCTASK_run(0);
    if (mStep == SEASON_STEP_START_DAY)
        StartDay();
    switch (mStep) {
    case SEASON_STEP_START_DAY:
        break;
    case SEASON_STEP_GAME:
        if (mState != SEASON_STOPPED) {
            cSeasonData& data = mData;
            fn_80570170(data.mSimulator);
            fn_805701AC(data.mSimulator);
            FinishGame();
        }
        break;
    case SEASON_STEP_ROSTER_MOVES: {
        cSeasonData& data = mData;
        fn_8054C814(data.mRosterMoves);
        lbl_8061930C->GetOwnerFinances()->UpdatePayrollRevenue(0);
        lbl_8061930C->GetOwnerFinances()->PassDays();
        if (IsSpringTraining() == true) {
            cDatabaseTableManager* database = lbl_8061930C;
            unsigned int count = database->CountPayloadRows();
            unsigned int user = lbl_8061930C->GetLabelRowWord(0);
            int today = database->GetPairedRowBoundaryKey();
            int day = fn_8056681C(data.mSchedule, today);
            for (unsigned int row = 0; row < count; ++row) {
                unsigned int organization = database->GetPayloadRowKey(row);
                if (organization != user && database->ReadPayloadValueByKey(0xE, organization)) {
                    SYNCTASK_run(0);
                    fn_80560B44(organization, day, 0);
                }
            }
        }
        switch (data.mRosterMoves->mResult) {
        case ROSTER_MOVES_DONE:
            mPreviousStep = mStep;
            mStep = SEASON_STEP_START_DAY;
            break;
        case ROSTER_MOVES_PLAYER_HEALED:
            mStop = SEASON_STOP_PLAYER_HEALED;
            mState = SEASON_STOPPED;
            break;
        case ROSTER_MOVES_STAY_OVER:
            mStop = SEASON_STOP_DISABLED_LIST;
            mState = SEASON_STOPPED;
            break;
        case ROSTER_MOVES_TRADE_OFFER:
            mStop = SEASON_STOP_TRADE_OFFER;
            mState = SEASON_STOPPED;
            break;
        }
        if (lbl_8061930C->GetOwnerFinances()->UpdateNews()) {
            mStop = SEASON_STOP_OWNER_NEWS;
            mState = SEASON_STOPPED;
        }
        break;
    }
    case SEASON_STEP_OFFSEASON:
        if (!mOffseason)
            StartOffseason(mKind);
        fn_80553E6C(mOffseason);
        switch (mOffseason->mStage) {
        case OFFSEASON_DONE:
            FillRosters();
            EndOffseason();
            mPreviousStep = mStep;
            mStep = SEASON_STEP_START_DAY;
            switch (mPhase) {
            case SEASON_PHASE_OFFSEASON:
                StartSpringTraining(mKind);
                break;
            case SEASON_PHASE_AFTER_SPRING_TRAINING:
                StartRegularSeason(mKind);
                break;
            case SEASON_PHASE_REGULAR:
                mState = SEASON_IDLE;
                break;
            }
            break;
        case OFFSEASON_RETIREMENTS:
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_RETIREMENTS;
            break;
        case OFFSEASON_DRAFT_ORDER:
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_DRAFT;
            break;
        case OFFSEASON_DRAFT_DONE:
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_DRAFT_DONE;
            break;
        case OFFSEASON_UNK5:
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_UNK18;
            break;
        case OFFSEASON_FREE_AGENTS:
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_FREE_AGENTS;
            break;
        case OFFSEASON_STAFF:
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_STAFF;
            break;
        case OFFSEASON_DRAFT:
            if (fn_805481D8(mOffseason->mDraft)) {
                mState = SEASON_STOPPED;
                mStop = SEASON_STOP_USER_PICK;
            }
            break;
        }
        break;
    }
}

// Makes what the season works with, before it is played.
void cSeason::CreateData()
{
    mData.Create(lbl_8061930C, mCalendar);
}

// Deletes it when the front end closes.
void cSeason::DeleteData()
{
    mData.Delete();
}

// The user picks a player in the draft. A good pick lets the draft go on.
void cSeason::DraftPlayer(unsigned int player)
{
    if (fn_805467E0(mOffseason->mDraft, player) == 0) {
        mPlayer = 0;
        mState = SEASON_RUNNING;
        mStop = SEASON_STOP_NONE;
    }
}

// Signs a player who was drafted.
int cSeason::SignPlayer(unsigned int player, float salary, int years, int isUser)
{
    return fn_80546A24(mOffseason->mDraft, player, salary, years, isUser);
}

// The draft, or 0 when it is not the offseason.
cPlayerDraft* cSeason::GetDraft() const
{
    if (!mOffseason)
        return 0;
    return mOffseason->mDraft;
}

// The players who can be drafted.
cPickList<int>* cSeason::GetDraftPlayers()
{
    return fn_80553E4C(mOffseason);
}

// The clubs in the order they draft.
cPickList<int>* cSeason::GetDraftTurns()
{
    return fn_80553E54(mOffseason);
}

// A third list of the draft.
cPickList<int>* cSeason::GetDraftUnk3500()
{
    return fn_80553E60(mOffseason);
}

// Ranks the clubs of a set by strength, and by payroll too when byPayroll is set, and stores the
// places.
void cSeason::RankTeams(unsigned int teams, int byPayroll)
{
    cTeamRanking ranking(teams);
    if (byPayroll) {
        fn_8057CBA4(&ranking);
        fn_8057C9D0(&ranking, 0);
        fn_8057CAF8(&ranking);
        fn_8057C9D0(&ranking, 1);
    } else {
        fn_8057CAF8(&ranking);
        fn_8057C9D0(&ranking, 1);
    }
}

// Whether the regular season has just ended.
int cSeason::IsRegularSeasonOver()
{
    if (mStop == SEASON_STOP_END_OF_REGULAR_SEASON)
        return 1;
    if (IsRegularSeason())
        return IsScheduleOver();
    return 0;
}

// Whether the playoffs have just ended.
int cSeason::ArePlayoffsOver()
{
    if (mStop == SEASON_STOP_END_OF_PLAYOFFS)
        return 1;
    if (IsPlayoffs() && GetPlayoffRound() == 10)
        return 1;
    return 0;
}

// Whether spring training has just ended.
int cSeason::IsSpringTrainingOver()
{
    if (mStop == SEASON_STOP_END_OF_SPRING_TRAINING)
        return 1;
    if (IsSpringTraining())
        return IsScheduleOver();
    return 0;
}

// Whether the last game of every level has been played. Without a schedule for the lowest level,
// only the majors count.
int cSeason::IsScheduleOver()
{
    cDatabaseTableManager* database = lbl_8061930C;
    int majors = database->CountPairedRows(0);
    int tripleA = database->CountPairedRows(1);
    int doubleA = database->CountPairedRows(2);
    int singleA = database->CountPairedRows(3);
    if (database->HasPairedRowHeaderCode(majors - 1, 0)
        && (!singleA
            || (database->HasPairedRowHeaderCode(tripleA - 1, 1) == 1
                && database->HasPairedRowHeaderCode(doubleA - 1, 2) == 1
                && database->HasPairedRowHeaderCode(singleA - 1, 3) == 1)))
        return 1;
    return 0;
}

// Starts a season of a kind. The flags say which rosters it starts with and how its draft goes
// round; the two modes say how the user takes part in the amateur draft and in the fantasy draft,
// 0 for not at all. With no draft to hold, the offseason is over at once.
void cSeason::Start(int kind, int flags, int draftMode, int fantasyDraftMode)
{
    cDatabaseTableManager* database = lbl_8061930C;
    cSeasonData& data = mData;
    SetKind(kind);
    SetInnings();
    Reset();
    fn_804EAEE0(data.mPoints);
    if (flags & START_RELOAD)
        fn_8007295C(database);
    if (flags & START_UNK4)
        ClearPlayerFlags();

    cPlayerDraft* draft = new ((cMemHeap*)0x100) cPlayerDraft;
    fn_80547610(draft, 0, 0);
    if (mKind == SEASON_DYNASTY) {
        ResetStaffRatings();
        fn_8054788C(draft, 0);
    } else if (mKind == SEASON_OWNER) {
        RemoveManagers();
        fn_8054788C(draft, 1);
    }
    delete draft;

    if (mKind == SEASON_OWNER) {
        database->GetOwnerFinances()->Reset();
        database->GetOwnerStadium()->SetDefaults();
        database->GetSavedGameOptions()->mUnk1E0 = 0;
    }
    lbl_8061930C->GetEmailInbox()->Reset();
    StartOffseason(mKind);
    fn_80554228(mOffseason);
    mIsDraftPending = 0;
    mIsFantasyDraftPending = 0;
    int hasDraft = draftMode && (flags & (START_DRAFT_SNAKE | START_DRAFT_STRAIGHT | START_DRAFT_RANDOM));
    int hasFantasyDraft = fantasyDraftMode ? 1 : 0;
    if (hasFantasyDraft == 1) {
        int order = cFESettings::Get()->mData.mUnk58C;
        fn_80554284(mOffseason, order, fantasyDraftMode);
        fn_8007C134(database);
        if (order == DRAFT_RANDOM)
            mIsFantasyDraftPending = 1;
    } else if (mKind == SEASON_DYNASTY) {
        fn_80554284(mOffseason, DRAFT_SNAKE, 1);
        fn_805542A8(mOffseason);
    } else if (mKind == SEASON_OWNER) {
        fn_80554284(mOffseason, DRAFT_SNAKE, 1);
        fn_805542CC(mOffseason);
    }
    if (hasDraft == 1) {
        int order = DRAFT_RANDOM;
        if (flags & START_DRAFT_SNAKE)
            order = DRAFT_SNAKE;
        else if (flags & START_DRAFT_STRAIGHT)
            order = DRAFT_STRAIGHT;
        if (order == DRAFT_RANDOM)
            mIsDraftPending = 1;
        fn_80554260(mOffseason, order, draftMode);
        mStep = SEASON_STEP_OFFSEASON;
        mPhase = SEASON_PHASE_REGULAR;
        mTargetDay = -1;
        mTargetTime = -1;
        mStop = SEASON_STOP_DRAFT;
        mState = SEASON_STOPPED;
    }
    if (!hasFantasyDraft && !hasDraft)
        EndOffseason();
    if (mKind != SEASON_UNK2)
        fn_80077CF8(database);
    fn_80564E6C(data.mSchedule);
    mDay = mFirstDay = lbl_8061930C->GetPairedRowBoundaryKey();
    mDaysToGo = 0;
    fn_805526D4();
    AfterLoad();
}

// Starts the drafts of an offseason that has begun, with the flags and modes of Start.
void cSeason::StartDrafts(int flags, int draftMode, int fantasyDraftMode)
{
    if (!mOffseason)
        StartOffseason(mKind);
    fn_80554228(mOffseason);
    int hasDraft = draftMode && (flags & (START_DRAFT_SNAKE | START_DRAFT_STRAIGHT | START_DRAFT_RANDOM));
    if (hasDraft == 1) {
        int order = DRAFT_RANDOM;
        if (flags & START_DRAFT_SNAKE)
            order = DRAFT_SNAKE;
        else if (flags & START_DRAFT_STRAIGHT)
            order = DRAFT_STRAIGHT;
        if (order == DRAFT_RANDOM)
            mIsDraftPending = 1;
        fn_80554260(mOffseason, order, draftMode);
        mStep = SEASON_STEP_OFFSEASON;
        mPhase = SEASON_PHASE_REGULAR;
        mTargetDay = -1;
        mTargetTime = -1;
        mStop = SEASON_STOP_DRAFT;
        mState = SEASON_STOPPED;
    }
    if (fantasyDraftMode) {
        int order = cFESettings::Get()->mData.mUnk58C;
        fn_80554284(mOffseason, order, fantasyDraftMode);
        if (order == DRAFT_RANDOM)
            mIsFantasyDraftPending = 1;
        fn_8007C134(lbl_8061930C);
    }
}

// Ends the season for good: an owner's awards are counted first when giveAwards is set, then the
// money, the messages, the schedules and the season's state are cleared.
void cSeason::End(int giveAwards)
{
    if (mKind == SEASON_OWNER) {
        if (giveAwards) {
            if (IsRegularSeasonOver())
                CountAwards(0);
            else if (ArePlayoffsOver() || IsPlayoffs())
                CountAwards(1);
        }
        lbl_8061930C->GetSavedGameOptions()->mUnk1E0 = 1;
    }
    lbl_8061930C->GetOwnerStadium()->ResetState();
    lbl_8061930C->ClearLabelRows();
    fn_8007295C(lbl_8061930C);
    lbl_8061930C->GetOwnerFinances()->EndSeason();
    lbl_8061930C->GetEmailInbox()->Reset();
    Reset();
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level)
        lbl_8061930C->ClearPairedRows(level);
    fn_800766B8(lbl_8061930C, 0);
    mKind = SEASON_NONE;
    mPhase = SEASON_PHASE_NONE;
    mState = SEASON_IDLE;
    mStep = SEASON_STEP_START_DAY;
    mPreviousStep = SEASON_STEP_START_DAY;
    mStop = SEASON_STOP_NONE;
    if (mOffseason) {
        delete mOffseason;
        mOffseason = 0;
    }
}

// Gives the user an organization. A new one starts its goals over, and the drafts that waited for
// the choice can be put in order.
void cSeason::SetUserOrganization(unsigned int organization)
{
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int previous = 0;
    if (database->CountLabelRows())
        previous = database->GetLabelRowWord(0);
    database->ClearLabelRows();
    unsigned char name[9] = "Franchy";
    unsigned short label[9];
    USTR_frombytes(label, name);
    database->AppendLabelRow(label);
    database->SetLabelRowWord(0, organization);
    database->GetOwnerStadium()->SetStoredKey(organization);
    database->SetPayloadHighFlag(organization, 0);
    {
        cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
        goals.Reset(0);
    }
    if (previous != organization)
        database->WritePayloadValueByKey(0xF, organization, 0);
    if (mIsDraftPending) {
        fn_805482D4(mOffseason->mDraft);
        mIsDraftPending = 0;
    }
    if (mIsFantasyDraftPending) {
        fn_805483C4(mOffseason->mDraft);
        mIsFantasyDraftPending = 0;
    }
}

// The number of the recording of a last name for the announcers, or 0 when there is none.
int cSeason::GetAudioID(const char* name)
{
    int id = fn_805421B8(mData.mAudioNames, name);
    if (id <= 0)
        id = 0;
    else
        id += 20000;
    return id;
}

// Sets the kind of season.
void cSeason::SetKind(int kind)
{
    mKind = kind;
}

// Goes on to the regular season. After spring training, the season stops to tell the user.
void cSeason::StartRegularSeason(int)
{
    mPhase = SEASON_PHASE_REGULAR;
    mPreviousStep = mStep;
    mStep = SEASON_STEP_START_DAY;
    cDatabaseTableManager* database = lbl_8061930C;
    if (IsSpringTraining() == true) {
        fn_80565090(mData.mSchedule);
        lbl_8061930C->GetOwnerFinances()->StartSeason();
        mState = SEASON_STOPPED;
        mStop = SEASON_STOP_REGULAR_SEASON;
        RankTeams(RANK_MAJORS, 1);
    } else {
        fn_800766B8(database, 0);
    }
    int previousDay = mDay;
    mDay = lbl_8061930C->GetPairedRowBoundaryKey();
    mTime = lbl_8061930C->GetPairedRowBoundaryValue();
    mDaysToGo = mDay - previousDay;
    UpdatePhase();
}

// Goes on to spring training. Every third year, each organization's place in the ranking is noted
// for the owner's long goals.
void cSeason::StartSpringTraining(int)
{
    cDatabaseTableManager* database = lbl_8061930C;
    fn_80077DAC(database);
    database->ResetPayloadEntries(database->GetLabelRowWord(0));
    fn_8056503C(mData.mSchedule);
    database->GetOwnerFinances()->StartSeason();
    mPhase = SEASON_PHASE_SPRING_TRAINING;
    mDay = database->GetPairedRowBoundaryKey();
    mPreviousStep = mStep;
    mStep = SEASON_STEP_START_DAY;
    mState = SEASON_STOPPED;
    mStop = SEASON_STOP_SPRING_TRAINING;

    unsigned int user = database->GetLabelRowWord(0);
    int count = database->CountPayloadRows();
    if (database->ReadPayloadValueByKey(0xF, user) % 3 == 0) {
        database->WritePayloadValueByKey(0x22, user, 0);
        for (int row = 0; row < count; ++row) {
            if (database->ReadPayloadIntByRow(0xE, row)) {
                unsigned int organization = database->GetPayloadRowKey(row);
                unsigned int team = database->ReadPayloadIntByKey(0, organization);
                database->WritePayloadValueByKey(0x10, organization, database->ReadLookupIntByKey(0x36, team));
            }
        }
    }
    cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
    goals.Reset(1);
}

// Counts the regular season's awards, has the playoffs scheduled and goes on to their first day.
void cSeason::EndRegularSeason(int)
{
    cSeasonData& data = mData;
    CountAwards(0);
    fn_80564EB0(data.mSchedule);
    if (!fn_80566520(data.mSchedule)) {
        cDatabaseTableManager* database = lbl_8061930C;
        fn_80077CF8(database);
        fn_80077DAC(database);
        unsigned int count = database->CountPayloadRows();
        for (unsigned int row = 0; row < count; ++row)
            database->WritePayloadIntByRow(0x12, row, 0);
        int previousDay = mDay;
        mPhase = SEASON_PHASE_PLAYOFFS;
        mDay = database->GetPairedRowBoundaryKey();
        mTime = database->GetPairedRowBoundaryValue();
        mDaysToGo = mDay - previousDay;
        mFirstDay = -1;
        mTargetDay = -1;
        mTargetTime = -1;
    }
    mPreviousStep = mStep;
    mStep = SEASON_STEP_START_DAY;
    mState = SEASON_IDLE;
}

// Counts the year's awards and goes on to the offseason.
void cSeason::EndPlayoffs(int)
{
    lbl_8061930C->GetOwnerFinances()->SaveYearBalance();
    unsigned int user = lbl_8061930C->GetLabelRowWord(0);
    fn_80552054(lbl_8061930C->ReadPayloadIntByKey(0, user));
    CountAwards(1);
    mPreviousStep = mStep;
    mStep = SEASON_STEP_OFFSEASON;
    mDay = lbl_8061930C->GetPairedRowBoundaryKey() + 1;
    mTime = -1;
    mTargetDay = -1;
    mTargetTime = -1;
    mFirstDay = -1;
    mDaysToGo = 0;
    AdvancePayrolls();
    mPhase = SEASON_PHASE_OFFSEASON;
}

// Fills the rosters of every club but the user's with the free agents that are left.
void cSeason::FillRosters()
{
    cPlayerList<3250> freeAgents;
    fn_80538368(&freeAgents, 0);
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int user = database->GetLabelRowWord(0);
    int count = database->CountPayloadRows();
    for (int row = 0; row < count; ++row) {
        if (database->GetPayloadRowKey(row) != user && database->ReadPayloadIntByRow(0xE, row))
            fn_8055EBAC(database->ReadPayloadReferenceByRow(0, row), &freeAgents);
    }
    // The answer is not used.
    IsOffseason();
}

// Starts the offseason.
void cSeason::StartOffseason(int)
{
    if (!mOffseason)
        mOffseason = new ((cMemHeap*)0x100) cOffseason;
    fn_805536B4(mOffseason);
    mWasDeadlineShown = 0;
}

// Ends the offseason.
void cSeason::EndOffseason()
{
    fn_80553DA0(mOffseason);
    if (mOffseason) {
        delete mOffseason;
        mOffseason = 0;
    }
}

// Ends the offseason when the user has no part in the draft.
void cSeason::LeaveOffseason()
{
    if (mOffseason->mDraft->mPickMode == 0)
        EndOffseason();
}

// Goes on playing days until something stops the season.
void cSeason::Play()
{
    if (mState != SEASON_STOPPED) {
        cDatabaseTableManager* database = lbl_8061930C;
        int previousDay = mDay;
        mDay = database->GetPairedRowBoundaryKey();
        mTime = database->GetPairedRowBoundaryValue();
        mDaysToGo = mDay - previousDay;
        mFirstDay = mDay;
        mTargetDay = -1;
        mTargetTime = -1;
        mState = SEASON_RUNNING;
    }
}

// Plays days up to a given one, or to the end of the schedule when that comes first.
void cSeason::PlayToDay(int day)
{
    if (mState != SEASON_STOPPED) {
        cDatabaseTableManager* database = lbl_8061930C;
        mFirstDay = database->GetPairedRowBoundaryKey();
        int lastTime = database->GetPairedRowBoundaryValue();
        int lastDay = database->GetPairedRowBoundaryKey();
        for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
            int game = database->GetLastPairedRowIndex(level);
            if (game != -1) {
                int gameDay = database->GetPairedRowSortKey(game, level);
                int gameTime = database->GetPairedRowHeaderValue(game, level);
                if (lastDay <= gameDay) {
                    lastDay = gameDay;
                    if (lastTime < gameTime)
                        lastTime = gameTime;
                }
            }
        }
        if (day > lastDay)
            day = lastDay + 1;
        if (mState != SEASON_RUNNING || (mTargetDay != -1 && mTargetDay < day)) {
            mTargetDay = day;
            mTargetTime = 0;
        }
        mState = SEASON_RUNNING;
    }
}

// The day of the first game that has not been played.
int cSeason::GetCurrentDay() const
{
    return lbl_8061930C->GetPairedRowBoundaryKey();
}

// Stops playing days.
void cSeason::Stop()
{
    mState = SEASON_IDLE;
}

// Clears a field of every player in the league.
void cSeason::ClearPlayerFlags()
{
    cDatabaseTableManager* database = lbl_8061930C;
    cPlayerDraft* draft = new ((cMemHeap*)0x100) cPlayerDraft;
    fn_80547594(draft, 1);
    fn_80547610(draft, 1, 1);
    for (unsigned int i = 0; i < draft->mPlayers.GetCount(); ++i)
        database->WriteAuxiliaryIntByKey(0xB, draft->mPlayers[i], 0);
    delete draft;
}

// Gives every coach, scout and trainer the same rating, because the staff has no part in a dynasty.
void cSeason::ResetStaffRatings()
{
    cDatabaseTableManager* database = lbl_8061930C;
    int numRatings0 = fn_80085FB0();
    for (unsigned int row = 0; row < database->CountTable0Rows(); ++row) {
        for (int field = 0; field < numRatings0; ++field)
            database->WriteTable0IntByRow(fn_80085FB8(field), row, DYNASTY_STAFF_RATING);
    }
    int numRatings1 = fn_8052DD18();
    for (unsigned int row = 0; row < database->CountTable1Rows(); ++row) {
        for (int field = 0; field < numRatings1; ++field)
            database->WriteTable1IntByRow(fn_8052DD20(field), row, DYNASTY_STAFF_RATING);
    }
    int numRatings2 = fn_8053125C();
    for (unsigned int row = 0; row < database->CountTable2Rows(); ++row) {
        for (int field = 0; field < numRatings2; ++field)
            database->WriteTable2IntByRow(fn_80531264(field), row, DYNASTY_STAFF_RATING);
    }
    int numRatings3 = fn_8053DDE8();
    for (unsigned int row = 0; row < database->CountTable3Rows(); ++row) {
        for (int field = 0; field < numRatings3; ++field)
            database->WriteTable3IntByRow(fn_8053DDF0(field), row, DYNASTY_STAFF_RATING);
    }
    int numRatings4 = fn_80599A64();
    for (unsigned int row = 0; row < database->CountTable4Rows(); ++row) {
        for (int field = 0; field < numRatings4; ++field)
            database->WriteTable4IntByRow(fn_80599A6C(field), row, DYNASTY_STAFF_RATING);
    }
    database->PopulateSecondaryTableStorage();
}

// Takes the managers without a club out of the league, for the owner mode.
void cSeason::RemoveManagers()
{
    cDatabaseTableManager* database = lbl_8061930C;
    for (unsigned int row = fn_8008FCC8(0) == 1; row < database->CountManagerRows(); ++row) {
        if (!database->ReadManagerIntByRow(0xE, row)
            && fn_8007C034(database, 0, database->GetManagerRowKey(row)) == 1)
            --row;
    }
    database->ImportPrimaryTableStorage();
}

// Whether spring training is being played.
bool cSeason::IsSpringTraining() const
{
    return fn_80566674(mData.mSchedule);
}

// Whether the regular season is being played.
bool cSeason::IsRegularSeason() const
{
    return fn_80566520(mData.mSchedule);
}

// Whether the playoffs are being played.
int cSeason::IsPlayoffs() const
{
    return fn_80566570(mData.mSchedule);
}

// The round of the playoffs that is played now.
int cSeason::GetPlayoffRound() const
{
    return fn_80569128(mData.mSchedule);
}

// Whether it is the offseason.
int cSeason::IsOffseason() const
{
    if (mOffseason)
        return 1;
    return 0;
}

// The user leaves the free agents to the other clubs.
void cSeason::PassOnFreeAgents()
{
    if (mOffseason)
        fn_8055395C(mOffseason);
}

// How far the offseason has come.
int cSeason::GetOffseasonStage() const
{
    if (!mOffseason)
        return OFFSEASON_DONE;
    return mOffseason->mStage;
}

// Whether the draft is a fantasy draft, where the whole league can be picked.
int cSeason::IsFantasyDraft() const
{
    return mOffseason && mOffseason->IsFantasyDraft();
}

// Goes on after a stop, once the user has seen or answered it. 0 when the season did not stop or
// when clubs still bid for free agents.
int cSeason::Resume(int isUser)
{
    int isResumed = 0;
    switch (mStop) {
    case SEASON_STOP_TRADE_OFFER:
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        mState = SEASON_RUNNING;
        isResumed = 1;
        break;
    case SEASON_STOP_INJURY: {
        unsigned int team = fn_80077BC4(lbl_8061930C, mPlayer);
        if (team)
            fn_80562E34(team);
        mState = SEASON_IDLE;
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        isResumed = 1;
        break;
    }
    case SEASON_STOP_PLAYER_HEALED: {
        cDatabaseTableManager* database = lbl_8061930C;
        unsigned int team = fn_80077BC4(database, GetHealedPlayer());
        if (team)
            fn_80563140(team, GetHealedPlayer());
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        mState = SEASON_RUNNING;
        isResumed = 1;
        break;
    }
    case SEASON_STOP_USER_PICK:
        if (mOffseason)
            fn_80546D5C(mOffseason->mDraft, 1);
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        mState = SEASON_RUNNING;
        isResumed = 1;
        break;
    case SEASON_STOP_STAFF:
        if (cFESettings::Get()->IsOwner() && mOffseason)
            fn_80546DB4(mOffseason->mDraft, 1);
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        mState = SEASON_RUNNING;
        isResumed = 1;
        break;
    case SEASON_STOP_UNK18:
        if (isUser && mOffseason) {
            fn_805542F0(mOffseason, 1);
            fn_80554410(mOffseason, 1);
        }
        // Fall through.
    case SEASON_STOP_ALL_STARS:
    case SEASON_STOP_TRADE_DEADLINE:
    case SEASON_STOP_RETIREMENTS:
    case SEASON_STOP_DRAFT:
    case SEASON_STOP_DRAFT_DONE:
    case SEASON_STOP_OWNER_NEWS:
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        mState = SEASON_RUNNING;
        isResumed = 1;
        break;
    case SEASON_STOP_FREE_AGENTS:
        fn_80553760(mOffseason, 1);
        if (mOffseason->mBidders) {
            fn_80553968(mOffseason);
        } else {
            fn_80553C1C(mOffseason, 1);
            mStop = SEASON_STOP_NONE;
            mPlayer = 0;
            mState = SEASON_RUNNING;
            isResumed = 1;
        }
        break;
    case SEASON_STOP_DISABLED_LIST: {
        cDatabaseTableManager* database = lbl_8061930C;
        fn_8056350C(fn_80075948(database, GetListedTeam()));
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        mState = SEASON_RUNNING;
        isResumed = 1;
        break;
    }
    case SEASON_STOP_NONE:
        break;
    case SEASON_STOP_RAINOUT:
        isResumed = 1;
        mState = SEASON_IDLE;
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        break;
    case SEASON_STOP_TARGET_DAY:
    case SEASON_STOP_END_OF_REGULAR_SEASON:
    case SEASON_STOP_END_OF_PLAYOFFS:
    default:
        isResumed = 1;
        mState = SEASON_IDLE;
        mStop = SEASON_STOP_NONE;
        mPlayer = 0;
        break;
    }
    return isResumed;
}

// Whether the season has games to play and waits to be told to play them.
int cSeason::IsReadyToPlay() const
{
    return mState == SEASON_IDLE
        && (mPhase == SEASON_PHASE_REGULAR || mPhase == SEASON_PHASE_PLAYOFFS
            || mPhase == SEASON_PHASE_SPRING_TRAINING);
}

// The player of the user's who is fit again.
unsigned int cSeason::GetHealedPlayer() const
{
    return fn_8054C940(mData.mRosterMoves);
}

// The injury that player had.
int cSeason::GetHealedInjury() const
{
    return fn_8054C94C(mData.mRosterMoves);
}

// The player the season stopped for.
unsigned int cSeason::GetPlayer() const
{
    return mPlayer;
}

// The player who may leave the disabled list.
unsigned int cSeason::GetListedPlayer() const
{
    return mData.mRosterMoves->mListedPlayer;
}

// The club of that player.
unsigned int cSeason::GetListedTeam() const
{
    return mData.mRosterMoves->mListedTeam;
}

// The list that player is on.
int cSeason::GetDisabledList() const
{
    return mData.mRosterMoves->mDisabledList;
}

// Whether every club of the users' organizations can play. Otherwise, the first club that cannot
// and what is wrong with it.
int cSeason::CheckUserRosters(unsigned int* team, int* problem)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int count = database->CountLabelRows();
    for (int user = 0; user < count; ++user) {
        unsigned int organization = database->GetLabelRowWord(user);
        for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
            *team = database->ReadPayloadIntByKey(fn_80083FC0(level), organization);
            *problem = CheckTeam(*team);
            if (*problem)
                return 0;
        }
    }
    return 1;
}

// The same for every club in the league.
int cSeason::CheckAllRosters(unsigned int* team, int* problem)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int count = database->CountPayloadRows();
    for (int row = 0; row < count; ++row) {
        int levels = 0;
        if (database->ReadPayloadIntByRow(0xE, row))
            levels = kTeamLevelCount;
        for (DatabaseTeamLevel level = kTeamLevelMajor; level < levels; ++level) {
            *team = database->ReadPayloadReferenceByRow(fn_80083FC0(level), row);
            *problem = CheckTeam(*team);
            if (*problem)
                return 0;
        }
    }
    return 1;
}

// Whether every organization can play, the users' too, with what can be put right done.
int cSeason::CheckRosters()
{
    unsigned int team = 0;
    int problem = 0;
    if (CheckOrganizations(1, 1, &team, &problem)) {
        // The answer is not used.
        IsOffseason();
        return 1;
    }
    return 0;
}

// Sets up the next game of a level for a user to play: the players' rest and streaks, and the
// first controller for the user's club.
void cSeason::SetUpUserGame(int level, int isSimulated, int hasFanInterest)
{
    if (SetUpGame(level, isSimulated, hasFanInterest)) {
        SetBullpenRest();
        SetNextVisitor();
        SetStreaks();
        cBackend* game = lbl_806192E0->mGames[0];
        cDatabaseTableManager* database = lbl_8061930C;
        cGameSettings* settings = game->mSettings;
        unsigned int home = game->GetTeam(TEAM_HOME)->GetTeamID();
        unsigned int away = game->GetTeam(TEAM_AWAY)->GetTeamID();
        for (unsigned int user = 0; user < database->CountLabelRows(); ++user) {
            unsigned int organization = database->GetLabelRowWord(user);
            if (fn_80075948(database, home) == organization)
                settings->SetController(TEAM_HOME, 0);
            else if (fn_80075948(database, away) == organization)
                settings->SetController(TEAM_AWAY, 0);
        }
    }
}

// Goes on with a game that is simulated in front of the user.
void cSeason::ShowSimulatedGame()
{
    if (mData.mSimulator->mActive == 1)
        fn_80570170(mData.mSimulator);
}

// Simulates one play.
int cSeason::SimulatePlay()
{
    return fn_805701E4(mData.mSimulator);
}

// Simulates the game up to an inning. Whether that ended it.
int cSeason::SimulateTo(int inning, int unk1, int unk2)
{
    cGameSimulator* simulator = mData.mSimulator;
    fn_805702CC(simulator, inning, unk1, unk2);
    return simulator->mBackend->IsGameOver();
}

// Picks the favorite of the game that was set up.
cBackend* cSeason::ChooseFavorite()
{
    cBackend* game = lbl_806192E0->mGames[0];
    game->mGame.mState->ChooseFavorite();
    return game;
}

// Simulates the rest of the user's game.
void cSeason::SimulateRest()
{
    fn_805700C0(mData.mSimulator, lbl_806192E0->mGames[0]);
}

// Stores a game that is over in the season: its result, the injuries, the goals of the users who
// played in it, and how much the fans cared.
void cSeason::FinishGame()
{
    int wasHurt[25][NUM_TEAM_SIDES];
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    cSeasonData& data = mData;
    NoteInjuries(wasHurt);
    fn_80076758(database, game);
    fn_80570138(data.mSimulator);
    for (int side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
        if (!data.mIsSimulated)
            fn_8057FF38(side);
    }
    data.mIsSimulated = 0;
    ReportInjuries(wasHurt);

    unsigned int home = game->GetTeam(TEAM_HOME)->GetTeamID();
    unsigned int away = game->GetTeam(TEAM_AWAY)->GetTeamID();
    if (!fn_80075808(home) && !fn_80075808(away))
        lbl_8061930C->GetEmailInbox()->Update(kEmailEventGamePlayed, 0);
    unsigned int homeOrganization = fn_80075948(database, home);
    unsigned int awayOrganization = fn_80075948(database, away);
    unsigned int user = database->GetLabelRowWord(0);
    int didAwayWin = game->GetTeam(TEAM_HOME)->GetRuns() <= game->GetTeam(TEAM_AWAY)->GetRuns();
    int isUserGame = homeOrganization == user || awayOrganization == user;
    unsigned int team = homeOrganization == user ? home : away;
    int didUserWin = (homeOrganization == user && !didAwayWin) || (awayOrganization == user && didAwayWin == 1);
    for (unsigned int i = 0; i < database->CountLabelRows(); ++i) {
        unsigned int organization = database->GetLabelRowWord(i);
        if (homeOrganization == organization || awayOrganization == organization) {
            cTeamGoals goals(organization, database);
            fn_8054F224(&goals);
            if (IsRegularSeason())
                fn_8054F3CC(&goals);
        }
    }
    if (isUserGame) {
        unsigned int fanInterest = GetFanInterest(game->mConditions->mSeasonGame, team);
        database->GetSavedGameOptions()->mUnk1FC = fanInterest > 0xFF ? 0xFF : fanInterest;
        database->GetSavedGameOptions()->mUnk200 = didUserWin;
    }
    database->AdvanceIndexedRowSequence(home);
    database->AdvanceIndexedRowSequence(away);
    if (mStep == SEASON_STEP_GAME) {
        mPreviousStep = mStep;
        mStep = SEASON_STEP_START_DAY;
    }
}

// Stores the game that a user has played.
void cSeason::RecordUserGame()
{
    fn_800767DC(lbl_8061930C, lbl_806192E0->mGames[0]);
}

// How much stronger or weaker than even a club is, -1 to 1, from the home club's side.
float cSeason::GetStrengthDifference(unsigned int team, int isAway)
{
    float difference = 0.0f;
    difference = (GetTeamStrength(team) - 0.5f) * 2.0f;
    if (lbl_8061994C)
        difference = lbl_80619950;
    if (isAway == 1)
        difference = -difference;
    return difference;
}

// How strong a club is, 0 to 1.
float cSeason::GetTeamStrength(unsigned int team)
{
    if (mIsStrengthForced == 1)
        return mForcedStrength;
    float strength = fn_8055248C(team);
    return strength / lbl_805FF3E4;
}

// The standings of a level, up to date, or 0 during the playoffs.
cStandings* cSeason::GetStandings(int level)
{
    cStandings* standings = 0;
    if (!Get()->IsPlayoffs()) {
        switch (level) {
        case kTeamLevelMajor:
            standings = GetMajorLeagueStandings();
            break;
        case kTeamLevelAAA:
            standings = GetTripleAStandings();
            break;
        case kTeamLevelAA:
            standings = GetDoubleAStandings();
            break;
        case kTeamLevelA:
            standings = GetSingleAStandings();
            break;
        default:
            standings = GetMajorLeagueStandings();
            break;
        }
    }
    return standings;
}

// The standings of the majors, up to date.
cStandings* cSeason::GetMajorLeagueStandings()
{
    cStandings* standings = mData.mMajorLeagueStandings;
    standings->Update();
    return standings;
}

// The standings of Triple-A.
cStandings* cSeason::GetTripleAStandings()
{
    cStandings* standings = mData.mTripleAStandings;
    standings->Update();
    return standings;
}

// The standings of Double-A.
cStandings* cSeason::GetDoubleAStandings()
{
    cStandings* standings = mData.mDoubleAStandings;
    standings->Update();
    return standings;
}

// The standings of Single-A.
cStandings* cSeason::GetSingleAStandings()
{
    cStandings* standings = mData.mSingleAStandings;
    standings->Update();
    return standings;
}

// The part of a club's year that a game is in. A playoff game is always late.
int cSeason::GetSeasonPart(int game, unsigned int team)
{
    if (IsPlayoffs() == 1)
        return SEASON_PART_LATE;
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int count = database->CountPairedRows(fn_80078A38(database, team));
    float part = float(game) / float(count);
    if (part <= 0.85f) {
        if (part > 0.6f)
            return SEASON_PART_MIDDLE;
        return SEASON_PART_EARLY;
    }
    return SEASON_PART_LATE;
}

// How much a club's fans care about a game, 0 to 10: about a rival or a club of the same league,
// a race in the standings, a streak. A setting of the programmers' menu forces it.
int cSeason::GetFanInterest(int game, unsigned int team)
{
    if (!lbl_80619954) {
        cDatabaseTableManager* database = lbl_8061930C;
        int level = fn_80078A38(database, team);
        if (level == kTeamLevelCount)
            return 10;
        cStandings* standings = GetStandings(level);
        int opponentKind = OPPONENT_OTHER_LEAGUE;
        unsigned int opponent = fn_8056A5F4(mCalendar, level, game, team);
        int isRival = fn_8055B078(database->GetRivals(), team, opponent);
        int isSameLeague = database->ReadLookupIntByKey(1, team) == database->ReadLookupIntByKey(1, opponent);
        int isPlayoffs = IsPlayoffs();
        int isSpringTraining = Get()->IsSpringTraining();
        if (isRival)
            opponentKind = isSameLeague ? OPPONENT_LEAGUE_RIVAL : OPPONENT_RIVAL;
        else if (isSameLeague)
            opponentKind = OPPONENT_SAME_LEAGUE;
        int streak = fn_8056B3CC(mCalendar, team);
        return fn_800D7160(fn_800D6FA0(), game, level, isPlayoffs, isSpringTraining, team, streak, standings,
                           opponentKind);
    }
    return lbl_80619958;
}

// Does nothing.
void cSeason::Unk800A3DF4()
{
}

// Reads a season from a saved file.
void cSeason::Load(char* buffer, unsigned int size, unsigned int sections, int unk)
{
    DatabaseBufferReader reader;
    lbl_8061930C->TransferSections(buffer, size, sections, unk, reader);
    SetKindFromSections(sections);
    AfterLoad();
}

// Finds out where in the year the season is.
void cSeason::AfterLoad()
{
    UpdatePhase();
    mPreviousStep = SEASON_STEP_ROSTER_MOVES;
    mDay = lbl_8061930C->GetPairedRowBoundaryKey();
}

// The message event of each day of the week, from Sunday on.
static const int sWeekdayEvents[] = {
    kEmailEventSunday, kEmailEventMonday, kEmailEventNone, kEmailEventWednesday,
    kEmailEventNone, kEmailEventFriday, kEmailEventNone
};

// Starts the next day. A new date brings messages for the owner and roster moves, and the season
// stops for the trade deadline and the all-star game. On the same day, the next game is played.
void cSeason::StartDay()
{
    cDatabaseTableManager* database = lbl_8061930C;
    if (mPhase == SEASON_PHASE_NONE)
        UpdatePhase();
    cSeasonData& data = mData;
    int day = database->GetPairedRowBoundaryKey();
    if (fn_805666E0(data.mSchedule, day) == 1) {
        mState = SEASON_STOPPED;
        mStop = SEASON_STOP_TARGET_DAY;
        return;
    }
    if ((mDay != day && mPreviousStep != SEASON_STEP_ROSTER_MOVES) || mDaysToGo > 0 || mWasDeadlineShown == 1) {
        if (!mDaysToGo) {
            mDaysToGo = day - mDay;
            if ((unsigned int)mDaysToGo > 5)
                mDaysToGo = 1;
        }
        PackedCalendarDate date = fn_80329FA0(day);
        if (database->GetSavedGameOptions()->mUnk1D4 == 1 && date.month == lbl_806877AC.month
            && date.day == lbl_806877AC.day && !mWasDeadlineShown) {
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_TRADE_DEADLINE;
            mWasDeadlineShown = 1;
            return;
        }
        mWasDeadlineShown = 0;
        if (mPhase == SEASON_PHASE_REGULAR) {
            unsigned int game = database->FindPairedRowCodeBoundary(kTeamLevelMajor);
            if (fn_8056AC44(mCalendar, game, kTeamLevelMajor) == 1
                && database->GetPairedRowSortKey(game, kTeamLevelMajor) == day) {
                fn_805404C8();
                mState = SEASON_STOPPED;
                mStop = SEASON_STOP_ALL_STARS;
            }
        }
        lbl_8061930C->GetEmailInbox()->Update(kEmailEventDay, day);
        lbl_8061930C->GetEmailInbox()->RemoveExpired(day);
        lbl_8061930C->GetEmailInbox()->Update(sWeekdayEvents[GregorianWeekday(date.month - 1, date.day, date.year)],
                                              day);
        unsigned char daysInMonth = fn_8032A2CC(date.month - 1, date.year);
        if (daysInMonth == date.day)
            lbl_8061930C->GetEmailInbox()->Update(kEmailEventMonthEnd, day);
        else if (date.day == 15)
            lbl_8061930C->GetEmailInbox()->Update(kEmailEventFifteenth, day);
        else if (date.day == 20)
            lbl_8061930C->GetEmailInbox()->Update(kEmailEventTwentieth, day);
        mDay = day;
        mStep = SEASON_STEP_ROSTER_MOVES;
        fn_8054C7D0(data.mRosterMoves);
        --mDaysToGo;
    } else if (!mOffseason && mTargetDay == -1 && !AreAllSchedulesOver()) {
        PlayNextGame();
    } else if (mTargetDay == -1) {
        StartNextPhase();
    } else {
        PlayNextGame();
    }
}

// Ends a run of days: at the last game of a part of the year the season stops. The playoffs are
// played to the end once every series is set.
void cSeason::EndDay()
{
    mState = SEASON_IDLE;
    mStep = SEASON_STEP_START_DAY;
    switch (mPhase) {
    case SEASON_PHASE_REGULAR: {
        cStandings* majors = GetMajorLeagueStandings();
        cStandings* tripleA = GetTripleAStandings();
        cStandings* doubleA = GetDoubleAStandings();
        cStandings* singleA = GetSingleAStandings();
        if (fn_805653B4(mData.mSchedule, majors, tripleA, doubleA, singleA) == 1) {
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_END_OF_REGULAR_SEASON;
        }
        break;
    }
    case SEASON_PHASE_PLAYOFFS:
        if (fn_80565BFC(mData.mSchedule) == 1) {
            if (AreAllSchedulesOver() == 1) {
                mState = SEASON_STOPPED;
                mStop = SEASON_STOP_END_OF_PLAYOFFS;
            } else {
                PlayToDay(GetCurrentDay() + 365);
                mState = SEASON_RUNNING;
            }
        }
        break;
    case SEASON_PHASE_SPRING_TRAINING:
        if (AreAllSchedulesOver() == 1) {
            mState = SEASON_STOPPED;
            mStop = SEASON_STOP_END_OF_SPRING_TRAINING;
        }
        break;
    }
}

// Tells the kind of season from the parts that a saved file has.
void cSeason::SetKindFromSections(unsigned int sections)
{
    switch (sections) {
    case DYNASTY_SECTIONS:
        mKind = SEASON_DYNASTY;
        break;
    case OWNER_SECTIONS:
        mKind = SEASON_OWNER;
        break;
    default:
        mKind = SEASON_NONE;
        break;
    }
}

// Finds the part of the year from the schedule.
void cSeason::UpdatePhase()
{
    cSeasonData& data = mData;
    if (fn_80566570(data.mSchedule) == 1)
        mPhase = SEASON_PHASE_PLAYOFFS;
    else if (fn_80566520(data.mSchedule) == true)
        mPhase = SEASON_PHASE_REGULAR;
    else if (fn_80566674(data.mSchedule) == true)
        mPhase = SEASON_PHASE_SPRING_TRAINING;
}

// Ends the part of the year that is over and starts the next one: a new round of the playoffs, the
// offseason, or its second half after spring training.
void cSeason::StartNextPhase()
{
    if (!AreAllSchedulesOver()) {
        PlayNextGame();
        mStep = SEASON_STEP_GAME;
    } else {
        switch (mPhase) {
        case SEASON_PHASE_OFFSEASON:
            mStep = SEASON_STEP_OFFSEASON;
            break;
        case SEASON_PHASE_REGULAR:
            EndRegularSeason(mKind);
            break;
        case SEASON_PHASE_PLAYOFFS: {
            cSeasonData& data = mData;
            if (fn_80565BFC(data.mSchedule) == 1) {
                EndPlayoffs(mKind);
            } else {
                cSeasonAwards* awards = data.mAwards;
                fn_8053FAD4(awards);
                fn_8053FB70(awards);
                fn_80564EB0(data.mSchedule);
                mPreviousStep = mStep;
                mStep = SEASON_STEP_START_DAY;
                mState = SEASON_IDLE;
            }
            break;
        }
        case SEASON_PHASE_SPRING_TRAINING:
            if (!mOffseason)
                mOffseason = new ((cMemHeap*)0x100) cOffseason;
            fn_80553754(mOffseason);
            mStep = SEASON_STEP_OFFSEASON;
            mPhase = SEASON_PHASE_AFTER_SPRING_TRAINING;
            break;
        case SEASON_PHASE_AFTER_SPRING_TRAINING:
            StartRegularSeason(mKind);
            break;
        }
    }
}

// Whether every level has played its last game. A level without a schedule has.
int cSeason::AreAllSchedulesOver()
{
    cDatabaseTableManager* database = lbl_8061930C;
    int areOver = 1;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        int isOver = !database->CountPairedRows(level)
            || database->HasPairedRowHeaderCode(database->CountPairedRows(level) - 1, level);
        areOver = areOver && isOver;
    }
    return areOver;
}

// Whether the next game of a level is one for the users: their own club's, or the all-star game.
int cSeason::IsUserGame(int level)
{
    cDatabaseTableManager* database = lbl_8061930C;
    for (unsigned int user = 0; user < database->CountLabelRows(); ++user) {
        unsigned int team = database->ReadPayloadIntByKey(fn_80083FC0(level), database->GetLabelRowWord(user));
        unsigned int game = database->FindPairedRowCodeBoundary(level);
        if (game < database->CountPairedRows(level)) {
            unsigned int home = database->GetPairedRowTag(game, 0, level);
            unsigned int away = database->GetPairedRowTag(game, 1, level);
            if (home != away
                && (home == team || away == team || fn_80075808(home) == 1 || fn_80075808(away) == 1))
                return 1;
        }
    }
    return 0;
}

// Sets up the next game of a level: the clubs, how strong they are and who plays for them. 0 when
// there is no game, or when it was rained out or is not needed.
int cSeason::SetUpGame(int level, int isSimulated, int hasFanInterest)
{
    if (mPreviousStep == SEASON_STEP_ROSTER_MOVES)
        mPreviousStep = SEASON_STEP_START_DAY;
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    cGameSettings* settings = game->mSettings;
    settings->CopyFrom(database->GetSavedGameOptions());
    settings->SetController(TEAM_HOME, -1);
    settings->SetController(TEAM_AWAY, -1);

    cSeasonCalendar* calendar = mCalendar;
    int seasonGame = database->FindPairedRowCodeBoundary(level);
    int count = database->CountPairedRows(level);
    int day = database->GetPairedRowSortKey(seasonGame, level);
    int timeOfDay = fn_8032A278(database->GetPairedRowHeaderValue(seasonGame, level));
    if (count == seasonGame) {
        EndDay();
        return 0;
    }
    unsigned int home = database->GetPairedRowTag(seasonGame, 0, level);
    unsigned int away = database->GetPairedRowTag(seasonGame, 1, level);
    int city = database->ReadLookupIntByKey(0, home);
    if (!fn_8056AC44(calendar, seasonGame, level)) {
        cSeasonData& data = mData;
        if (fn_80565FD4(data.mSchedule, city, seasonGame) == 1) {
            mMovedGame.mDay = database->GetPairedRowSortKey(seasonGame, level);
            mMovedGame.mTime = database->GetPairedRowHeaderValue(seasonGame, level);
            mMovedGame.mHome = database->GetPairedRowTag(seasonGame, 0, level);
            mMovedGame.mAway = database->GetPairedRowTag(seasonGame, 1, level);
            int newGame = fn_80566144(data.mSchedule, level, seasonGame);
            if (newGame != -1) {
                mState = SEASON_STOPPED;
                mStop = SEASON_STOP_RAINOUT;
                mMovedGame.mGame = seasonGame;
                mMovedGame.mNewGame = newGame;
                mMovedGame.mLevel = level;
                return 0;
            }
            mMovedGame.mDay = -1;
            mMovedGame.mTime = -1;
            mMovedGame.mHome = 0;
            mMovedGame.mAway = 0;
        }
    }
    if (!home || !away || (home == away && IsPlayoffs() == 1)) {
        database->MarkPairedRow(level, seasonGame);
        return 0;
    }

    int introduction = 2;
    game->Reset();
    game->SetDate(level, seasonGame, day, timeOfDay);
    if (IsSpringTraining() == true)
        introduction = database->ReadPayloadValueByKey(0x14, fn_80075948(database, home));
    game->mConditions->mUnk1C = introduction;

    cSeasonData& data = mData;
    float strength1 = fn_80574750(data.mStrengths, home);
    float strength2 = fn_80574798(data.mStrengths, home);
    float strength3 = fn_805747E4(data.mStrengths, home);
    float strength4 = fn_80574830(data.mStrengths, home);
    game->SetUnk90(strength1);
    game->SetUnk94(strength2);
    game->SetUnk98(strength3);
    game->SetUnk9C(strength4);

    int homeLineup = 0;
    int awayLineup = 0;
    fn_80078E10(database, away, home, settings->mUnk2C, &awayLineup, &homeLineup);
    int homeRestDays = GetSeasonPart(seasonGame, home);
    int awayRestDays = GetSeasonPart(seasonGame, away);
    int homeRestMode = REST_TIRED_PLAYERS;
    int awayRestMode = REST_TIRED_PLAYERS;
    int isHomeUser = 0;
    cTeamSetup homeSetup;
    float strengthDifference = 0.0f;
    cTeamSetup awaySetup;
    if (mKind == SEASON_UNK2) {
        homeRestMode = REST_NOBODY;
        awayRestMode = REST_NOBODY;
    } else if (!isSimulated) {
        unsigned int users = database->CountLabelRows();
        for (unsigned int user = 0; user < users; ++user) {
            unsigned int team = database->ReadPayloadIntByKey(fn_80083FC0(level), database->GetLabelRowWord(user));
            if (team == home) {
                isHomeUser = 1;
                strengthDifference = GetStrengthDifference(home, 0);
                homeRestMode = REST_NOBODY;
            } else if (team == away) {
                if (!isHomeUser)
                    strengthDifference = GetStrengthDifference(away, 1);
                awayRestMode = REST_NOBODY;
            }
        }
        if (fn_80075808(home) == 1)
            homeRestMode = REST_NOBODY;
        if (fn_80075808(away) == 1)
            awayRestMode = REST_NOBODY;
    }
    homeSetup.mTeamID = home;
    homeSetup.mLineupType = homeLineup;
    homeSetup.mRestMode = homeRestMode;
    homeSetup.mRestDays = homeRestDays;
    awaySetup.mTeamID = away;
    awaySetup.mLineupType = awayLineup;
    awaySetup.mRestMode = awayRestMode;
    awaySetup.mRestDays = awayRestDays;
    game->mGame.mState->Setup(&homeSetup, &awaySetup, isSimulated, 0, strengthDifference);

    int homeInjuries = 0;
    int awayInjuries = 0;
    if (settings->mInjuries) {
        homeInjuries = fn_80078D00(database, home);
        awayInjuries = fn_80078D00(database, away);
    }
    game->GetTeam(TEAM_HOME)->mInjuriesLeft = homeInjuries;
    game->GetTeam(TEAM_AWAY)->mInjuriesLeft = awayInjuries;
    fn_8057001C(data.mSimulator, game);

    int row = lbl_8061930C->GetSelectedStoredRow();
    game->mConditions->mUnk8C = 0;
    if (row != -1) {
        unsigned short label[32];
        char name[32];
        lbl_8061930C->CopyRowLabel(row, label, 32);
        USTR_strcpyW(name, label);
        unsigned int length = strlen(name);
        for (unsigned int i = 0; i < length; ++i) {
            int letter = name[i];
            if (isupper(letter))
                letter += 'a' - 'A';
            name[i] = letter;
        }
        if (strcmp(name, "murdoch") == 0)
            game->mConditions->mUnk8C = 1;
    }
    if (mKind != SEASON_UNK2 && IsUserGame(level) == 1) {
        if (hasFanInterest == 1)
            SetFanInterest();
        else
            game->mConditions->mFanInterest = 5;
        CalculateHomeWinningPercentage();
        SetVisitorStrength();
        SetAttendance();
    }
    return 1;
}

// Finds the earliest game that has not been played, at any level, and simulates it. The run of
// days ends at the target day or, without one, at a game of the users.
void cSeason::PlayNextGame()
{
    int nextGame = 0;
    cDatabaseTableManager* database = lbl_8061930C;
    int nextLevel = kTeamLevelCount;
    int nextDay = -1;
    int nextTime = -1;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        unsigned int game = database->FindPairedRowCodeBoundary(level);
        if (game < database->CountPairedRows(level)) {
            int day = database->GetPairedRowSortKey(game, level);
            int time = database->GetPairedRowHeaderValue(game, level);
            if ((nextDay == -1 || day <= nextDay) && (nextTime == -1 || time <= nextTime || day < nextDay)) {
                nextLevel = level;
                nextGame = game;
                nextDay = day;
                nextTime = time;
            }
        }
    }

    int isOver = 0;
    if (nextLevel > kTeamLevelA
        || (mTargetDay != -1
                && (nextDay > mTargetDay
                    || !(nextDay < mTargetDay || (nextDay == mTargetDay && nextTime <= mTargetTime))))
        || (mTargetDay == -1 && IsUserGame(nextLevel) == 1))
        isOver = 1;
    if (isOver == 1) {
        EndDay();
    } else {
        fn_8056808C(mData.mSchedule);
        unsigned int home = database->GetPairedRowTag(nextGame, 0, nextLevel);
        unsigned int away = database->GetPairedRowTag(nextGame, 1, nextLevel);
        if (!home || !away) {
            database->MarkPairedRow(nextLevel, nextGame);
            mPreviousStep = mStep;
            mStep = SEASON_STEP_START_DAY;
        } else if (SetUpGame(nextLevel, 1, 1) == 1 && mState != SEASON_STOPPED) {
            mStep = SEASON_STEP_GAME;
        } else {
            mStep = SEASON_STEP_START_DAY;
        }
    }
}

// Whether the trade deadline at the end of July has passed.
int cSeason::IsTradeDeadlineOver() const
{
    int day = GetCurrentDay();
    return fn_80329FA0(day).month > 7;
}

// Sets the length of the games for the kind of season: always nine innings.
void cSeason::SetInnings()
{
    cGameSettings* options = lbl_8061930C->GetSavedGameOptions();
    switch (mKind) {
    case SEASON_DYNASTY:
    case SEASON_OWNER:
        options->mInningLimit = 9;
        break;
    case SEASON_UNK2:
        options->mInningLimit = 9;
        options->mUnk1EC = 0;
        break;
    }
}

// Clears the state of the season and the game that is set up.
void cSeason::Reset()
{
    cSeasonData& data = mData;
    unsigned int team = lbl_8061930C->FindLookupKeyByFirstValue(0);
    cBackend* game = lbl_806192E0->mGames[0];
    cGameSettings* settings = game->mSettings;
    settings->CopyFrom(lbl_8061930C->GetSavedGameOptions());
    game->Reset();
    float strength1 = fn_80574750(data.mStrengths, team);
    float strength2 = fn_80574798(data.mStrengths, team);
    float strength3 = fn_805747E4(data.mStrengths, team);
    float strength4 = fn_80574830(data.mStrengths, team);
    game->SetUnk90(strength1);
    game->SetUnk94(strength2);
    game->SetUnk98(strength3);
    game->SetUnk9C(strength4);
    mPhase = SEASON_PHASE_NONE;
    mState = SEASON_IDLE;
    mStep = SEASON_STEP_START_DAY;
    mPreviousStep = SEASON_STEP_START_DAY;
    mStop = SEASON_STOP_NONE;
    mDay = GetCurrentDay();
    mTime = -1;
    mDaysToGo = 0;
    mFirstDay = -1;
    mTargetDay = -1;
    mTargetTime = -1;
    mIsStrengthForced = 0;
    mForcedStrength = 0.0f;
    mPlayer = 0;
    mUnkDC = 0;
    mUnkE0 = 0;
    mUnkE4 = 0;
    mMovedGame.Reset();
}

// Notes who on the two clubs is hurt before a game's injuries are stored, by place on the roster.
void cSeason::NoteInjuries(int (*isHurt)[2])
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    for (TeamSide side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
        unsigned int team = game->GetTeam(side)->GetTeamID();
        unsigned int count = database->GetIndexedRowWordCount(team);
        for (unsigned int i = 0; i < count; ++i) {
            unsigned int player = fn_8007F24C(database, team, i);
            int injury = database->ReadAuxiliaryIntByKey(0x1E, player);
            int days = database->ReadAuxiliaryIntByKey(0x1F, player);
            if (injury && days > 0)
                isHurt[i][side] = 1;
            else
                isHurt[i][side] = 0;
        }
    }
}

// Finds who got hurt in a game. A good trainer shortens the time out. The player loses the place in
// the rotation, and the season stops when it is the user's. One injury a club is enough.
void cSeason::ReportInjuries(int (*wasHurt)[2])
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned char i;
    mPlayer = 0;
    unsigned int user = database->GetLabelRowWord(0);
    for (TeamSide side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
        unsigned int team = game->GetTeam(side)->GetTeamID();
        unsigned int count = database->GetIndexedRowWordCount(team);
        for (i = 0; i < count; ++i) {
            if (!wasHurt[i][side]) {
                unsigned int player = fn_8007F24C(database, team, i);
                unsigned int club;
                if (fn_80075808(team) == 1)
                    club = fn_80077BC4(database, player);
                else
                    club = team;
                int injury = database->ReadAuxiliaryIntByKey(0x1E, player);
                int days = database->ReadAuxiliaryIntByKey(0x1F, player);
                if (injury && (days || injury != INJURY_SUSPENDED)) {
                    if (cFESettings::Get()->IsFranchise() && injury != INJURY_SUSPENDED && days != INJURY_FOR_GOOD) {
                        int row = fn_8007A11C(database, player);
                        int trainer = 36;
                        if (club)
                            trainer = database->ReadTable4IntByKey(
                                0xA, database->ReadPayloadReferenceByKey(0xD, fn_80075948(database, club)));
                        float skill = trainer >= 70 ? (trainer - 70) / 30.0f : (trainer - 70) / 34.0f;
                        float chance = fn_8056FFB0() * 0.4f;
                        days -= int(days * skill * chance);
                        if (days <= 0)
                            days = 1;
                        database->WriteAuxiliaryIntByRow(0x1F, row, days);
                    }
                    unsigned int rotation[5];
                    for (i = 0; i <= 4; ++i) {
                        rotation[i] = database->GetIndexedRowSequenceWord(club, i);
                        if (rotation[i] == player)
                            rotation[i] = 0;
                    }
                    database->RemoveIndexedRowWord(club, player);
                    fn_8007F330(database, club, player);
                    for (i = 0; i <= 4; ++i)
                        database->SetIndexedRowSequenceWord(club, rotation[i], i);
                    lbl_8061930C->GetEmailInbox()->SendInjury(player, club, injury, days);
                    if (days > 45)
                        database->WriteAuxiliaryIntByKey(0x33, player, 1);
                    if (fn_80075948(database, club) == user) {
                        mPlayer = player;
                        mState = SEASON_STOPPED;
                        mStop = SEASON_STOP_INJURY;
                    } else {
                        fn_8055EAFC(club);
                    }
                    break;
                }
            }
        }
    }
}

// Whether an organization is the first user's.
static inline int IsFirstUser(cDatabaseTableManager* database, unsigned int organization)
{
    return database->CountLabelRows() && organization == database->GetLabelRowWord(0);
}

// Puts the clubs that cannot play in order with free agents. With checkUser, the first user's clubs
// too. Otherwise, or when it does not work, the club and what is wrong with it.
int cSeason::CheckOrganizations(int checkUser, int, unsigned int* team, int* problem)
{
    cDatabaseTableManager* database = lbl_8061930C;
    cTeamList<130> teams;
    cPlayerList<3250> freeAgents;
    int hasFreeAgents = 0;
    fn_805371C4(&teams, 0x71FFFFFF);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int club = teams[i];
        int clubProblem = CheckTeam(club);
        if (clubProblem) {
            unsigned int organization = fn_80075948(database, club);
            int isUser = IsFirstUser(database, organization);
            if (isUser && !checkUser) {
                *team = club;
                *problem = clubProblem;
                return 0;
            }
            if (!hasFreeAgents) {
                fn_80538368(&freeAgents, 0);
                hasFreeAgents = 1;
            }
            if (IsOffseason() && mOffseason->mStage == OFFSEASON_DONE && !isUser)
                database->WritePayloadValueByKey(0x15, organization, 0xFFFF);
            int isStillWrong = fn_8055EBAC(club, &freeAgents);
            if (IsOffseason() && mOffseason->mStage == OFFSEASON_DONE && !isUser) {
                float payroll = fn_80079E74(database, organization);
                float budget = payroll * 1.1f;
                database->WritePayloadValueByKey(0x15, organization, fn_80079F90(database, budget));
            }
            if (isStillWrong) {
                *team = database->ReadPayloadIntByKey(0, organization);
                *problem = ROSTER_OVER_BUDGET;
                return 0;
            }
        }
    }
    return 1;
}

// What keeps a club from playing, or 0: too few players, too few pitchers, no money left.
int cSeason::CheckTeam(unsigned int team)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int problem = fn_8007F3A0(database, team);
    if (problem)
        return problem;
    unsigned int organization = fn_80075948(database, team);
    if (organization) {
        int fewest = 0;
        switch (fn_80078A38(database, team)) {
        case kTeamLevelMajor:
            fewest = 25;
            break;
        case kTeamLevelAAA:
            fewest = 20;
            break;
        case kTeamLevelAA:
            fewest = 20;
            break;
        case kTeamLevelA:
            fewest = 20;
            break;
        }
        if (database->GetIndexedRowWordCount(team) < fewest)
            return ROSTER_TOO_SMALL;
    }
    float money;
    int unk1;
    int unk2;
    int unk3;
    int pitchers;
    fn_80078AE0(database, team, &unk1, &unk2, &unk3, &pitchers);
    if (pitchers <= 9)
        return ROSTER_TOO_FEW_PITCHERS;
    if (fn_8007FDF8(database) == 12 || fn_8007FDF8(database) == 13) {
        int hasBudget = database->GetSavedGameOptions()->mUnk1E0 == 1;
        if (organization && hasBudget) {
            money = fn_80079EFC(database, organization);
            if (money < 0.0f)
                return ROSTER_OVER_BUDGET;
        }
    }
    return 0;
}

// Reads the calendar again.
void cSeason::ResetCalendar()
{
    fn_8056B8C0(mCalendar, lbl_8061930C);
}

// How good the pitcher is that a club starts next, 0 to 100, weighed against the rest of its
// rotation. A setting of the programmers' menu forces it.
float cSeason::GetStarterRating(unsigned int team)
{
    if (!lbl_8061995C) {
        cDatabaseTableManager* database = lbl_8061930C;
        int section = lbl_806192E0->mGames[0]->mGame.mState->mTeams[TEAM_AWAY].mLineup.mType;
        float total = 0.0f;
        float count = 0.0f;
        unsigned int player;
        int capacity = database->GetIndexedRowSectionMappingCapacity(team, section);
        for (int i = 0; i < capacity; ++i) {
            player = fn_8007DF5C(database, team, section, i);
            if (!fn_8007A270(database, player)) {
                total = total + database->ReadAuxiliaryIntByKey(0x16, player) + 1.0f;
                count += 1.0f;
            }
        }
        player = database->GetIndexedRowCurrentWord(team);
        total += (database->ReadAuxiliaryIntByKey(0x16, player) + 1.0f) * count;
        count += count;
        return total / (count * 5.0f);
    }
    return lbl_80619960;
}

// Tells the game how good the visitors are, by their starting pitcher. In the minors they are all
// alike.
void cSeason::SetVisitorStrength()
{
    cBackend* game = lbl_806192E0->mGames[0];
    if (fn_80078A38(lbl_8061930C, game->GetTeam(TEAM_HOME)->GetTeamID()) == kTeamLevelMajor)
        game->SetVisitorStrength(GetStarterRating(game->GetTeam(TEAM_AWAY)->GetTeamID()));
    else
        game->SetVisitorStrength(0.75f);
}

// At a home game of an owner's club, works out its winning percentage. Nothing uses it.
void cSeason::CalculateHomeWinningPercentage()
{
    if (mKind == SEASON_OWNER) {
        cDatabaseTableManager* database = lbl_8061930C;
        cBackend* game = lbl_806192E0->mGames[0];
        unsigned int team = database->ReadPayloadIntByKey(0, database->GetLabelRowWord(0));
        if (team == game->GetTeam(TEAM_HOME)->GetTeamID())
            fn_80551A80(team, 1);
    }
}

// How many games a club is behind the leader of its division, 0 for one that is in none.
static inline float GetGamesBehind(cStandings* standings, unsigned int team)
{
    int division = lbl_8061930C->ReadLookupIntByKey(1, team);
    if (division != NO_DIVISION)
        return fn_80574A04(standings, division, team);
    return 0.0f;
}

// Tells the game how full the park is. An owner's park has its own ticket prices. For the others,
// the payrolls of the two clubs count, the fans' interest and the race for the division. A game
// without the user's club is sold out.
void cSeason::SetAttendance()
{
    cDatabaseTableManager* database = lbl_8061930C;
    cBackend* game = lbl_806192E0->mGames[0];
    float attendance = 1.0f;
    int isUserGame = 0;
    unsigned int user = database->GetLabelRowWord(0);
    for (TeamSide side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
        if (fn_80075948(database, game->GetTeam(side)->GetTeamID()) == user)
            isUserGame = 1;
    }
    if (!isUserGame && mKind == SEASON_OWNER && game->IsSeasonAllStarGame() == 1
        && fn_80075CF0(cFESettings::FindTeam(database->ReadPayloadIntByKey(0, user)), Get()->GetCurrentDay()) == 1)
        isUserGame = 1;
    if (!isUserGame) {
        attendance = 1.0f;
    } else {
        unsigned int home = game->GetTeam(TEAM_HOME)->GetTeamID();
        unsigned int away = game->GetTeam(TEAM_AWAY)->GetTeamID();
        int level = fn_80078A38(database, home);
        cTeamRanking homeRanking(fn_80539A84(level));
        fn_8057CBA4(&homeRanking);
        float homePayroll = (6 - fn_8057CCA4(&homeRanking, home)) / 6.0f;
        int isOwnersPark = mKind == SEASON_OWNER && level == kTeamLevelMajor
            && (fn_80075948(database, home) == user || game->IsSeasonAllStarGame() == 1);
        if (isOwnersPark == 1) {
            attendance = database->GetOwnerFinances()->GetAttendance()->Fill(level);
        } else if (IsPlayoffs() == 1) {
            attendance = 1.0f;
        } else {
            cStandings* standings = 0;
            cTeamRanking awayRanking(fn_80539A84(fn_80078A38(database, away)));
            fn_8057CBA4(&awayRanking);
            float awayPayroll = (6 - fn_8057CCA4(&awayRanking, away)) / 6.0f;
            float interest = GetFanInterest(game->mConditions->mSeasonGame, home) / 10.0f;
            float race = 0.0f;
            switch (level) {
            case kTeamLevelMajor:
                standings = GetMajorLeagueStandings();
                break;
            case kTeamLevelAAA:
                standings = GetTripleAStandings();
                break;
            case kTeamLevelAA:
                standings = GetDoubleAStandings();
                break;
            case kTeamLevelA:
                standings = GetSingleAStandings();
                break;
            }
            float gamesBehind = GetGamesBehind(standings, home);
            if (gamesBehind > 1.0f)
                race = 1.0f / gamesBehind;
            else
                race = 1.0f;
            attendance = homePayroll * 0.7f + interest * 0.2f + awayPayroll * 0.05f + race * 0.05f;
            if (attendance < 0.0f)
                attendance = 0.0f;
            if (attendance > 1.0f)
                attendance = 1.0f;
        }
    }
    game->SetAttendance(attendance);
}

// Tells the game how much the fans of the user's club care about it. The all-star game has the
// most.
void cSeason::SetFanInterest()
{
    cDatabaseTableManager* database = lbl_8061930C;
    cBackend* game = lbl_806192E0->mGames[0];
    int userSide = NUM_TEAM_SIDES;
    unsigned int user = database->GetLabelRowWord(0);
    for (TeamSide side = TEAM_HOME; side <= TEAM_AWAY && userSide == NUM_TEAM_SIDES; ++side) {
        for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
            unsigned int team = database->ReadPayloadIntByKey(fn_80083FC0(level), user);
            if (game->GetTeam(side)->GetTeamID() == team) {
                userSide = side;
                break;
            }
        }
    }
    if (game->IsSeasonAllStarGame() == 1)
        game->mConditions->mFanInterest = 11;
    else if (userSide == NUM_TEAM_SIDES)
        game->mConditions->mFanInterest = 0;
    else
        game->mConditions->mFanInterest = GetFanInterest(game->mConditions->mSeasonGame,
                                                         game->GetTeam(userSide)->GetTeamID());
}

// Tells the game what it is worth to the two clubs, so that a tired bullpen pitches when it
// matters: 1 in the season, and more in the playoffs, most in the last game of a series.
void cSeason::SetBullpenRest()
{
    cBackend* game = lbl_806192E0->mGames[0];
    int homeStakes = 1;
    int awayStakes = 1;
    if (IsPlayoffs() == 1) {
        int level = game->mConditions->mLevel;
        int seasonGame = game->mConditions->mSeasonGame;
        cSeasonData& data = mData;
        int isLastRound = fn_805683AC(data.mSchedule, seasonGame, level);
        int isAwayDeciding = fn_80568464(data.mSchedule, seasonGame, 1, level);
        int isHomeDeciding = fn_80568464(data.mSchedule, seasonGame, 0, level);
        int decidingStakes = isLastRound ? 5 : 3;
        int otherStakes = isLastRound ? 4 : 2;
        awayStakes = isAwayDeciding ? decidingStakes : otherStakes;
        homeStakes = isHomeDeciding ? decidingStakes : otherStakes;
    }
    game->GetTeam(TEAM_HOME)->mGameStakes = homeStakes;
    game->GetTeam(TEAM_AWAY)->mGameStakes = awayStakes;
}

// Tells the game who comes to the home club's park after these visitors.
void cSeason::SetNextVisitor()
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    int level = game->mConditions->mLevel;
    unsigned int home = game->GetTeam(TEAM_HOME)->GetTeamID();
    int next = fn_8056A2F8(mCalendar, database->FindPairedRowCodeBoundary(level) + 1, 0, 1, level, home, 0, 0, 0, 26);
    if (next != -1 && next < database->CountPairedRows(level))
        game->mGame.mState->mUnk1D50 = database->ReadLookupIntByKey(2, database->GetPairedRowTag(next, 1, level));
}

// Tells the game how many games in a row the two clubs have won or lost.
void cSeason::SetStreaks()
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int home = game->mGame.GetState()->mTeams[TEAM_HOME].mRecord.mKey;
    unsigned int away = game->mGame.GetState()->mTeams[TEAM_AWAY].mRecord.mKey;
    game->GetTeam(TEAM_AWAY)->mUnkD74 = fn_800768E0(database, away);
    game->GetTeam(TEAM_HOME)->mUnkD74 = fn_800768E0(database, home);
}

// The new year begins: every organization's payrolls of the coming years move up by one, and the
// last year starts from nothing.
void cSeason::AdvancePayrolls()
{
    cDatabaseTableManager* database = lbl_8061930C;
    cTeamList<130> teams;
    fn_805371C4(&teams, 0x70000000 | RANK_MAJORS);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int organization = fn_80075948(database, teams[i]);
        database->WritePayloadValueByKey(0x16, organization, database->ReadPayloadValueByKey(0x17, organization));
        database->WritePayloadValueByKey(0x17, organization, database->ReadPayloadValueByKey(0x18, organization));
        database->WritePayloadValueByKey(0x18, organization, database->ReadPayloadValueByKey(0x19, organization));
        database->WritePayloadValueByKey(0x19, organization, 0);
    }
}

// What a player's awards are worth when a new contract is made. The offseason works it out.
int cSeason::GetAwardValue(unsigned int player, int unk1, int unk2, int unk3)
{
    return fn_80553CA8(mOffseason, player, unk1, unk2, unk3);
}

// Adds what was won this year to the organizations' lists of honors: the players' awards when the
// regular season ends, and the rounds of the playoffs at the end of the year.
void cSeason::CountAwards(int isEndOfYear)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int i;
    int place;
    if (!isEndOfYear) {
        cSeasonAwards* awards = mData.mAwards;
        if (cFESettings::Get()->IsOwner())
            fn_8053F79C(awards);
        CountAward(database, HONOR_MVP, fn_80077BC4(database, fn_8053FED8(awards, AWARD_MVP, 0, 0)));
        CountAward(database, HONOR_MVP, fn_80077BC4(database, fn_8053FED8(awards, AWARD_MVP, 1, 0)));
        CountAward(database, HONOR_ALL_STAR_MVP, fn_80077BC4(database, fn_8053FED8(awards, AWARD_ALL_STAR_GAME, 0, 0)));
        CountAward(database, HONOR_CY_YOUNG, fn_80077BC4(database, fn_8053FED8(awards, AWARD_CY_YOUNG, 0, 0)));
        CountAward(database, HONOR_CY_YOUNG, fn_80077BC4(database, fn_8053FED8(awards, AWARD_CY_YOUNG, 1, 0)));
        CountAward(database, HONOR_ROOKIE, fn_80077BC4(database, fn_8053FED8(awards, AWARD_ROOKIE, 0, 0)));
        CountAward(database, HONOR_ROOKIE, fn_80077BC4(database, fn_8053FED8(awards, AWARD_ROOKIE, 1, 0)));
        CountAward(database, HONOR_RELIEVER, fn_80077BC4(database, fn_8053FED8(awards, AWARD_RELIEVER, 0, 0)));
        CountAward(database, HONOR_RELIEVER, fn_80077BC4(database, fn_8053FED8(awards, AWARD_RELIEVER, 1, 0)));
        CountAward(database, HONOR_SILVER_SLUGGER, fn_80077BC4(database, fn_8053FED8(awards, AWARD_SILVER_SLUGGER_DH, 0, 0)));
        CountAward(database, HONOR_SILVER_SLUGGER, fn_80077BC4(database, fn_8053FED8(awards, AWARD_SILVER_SLUGGER_P, 1, 0)));
        for (i = AWARD_SILVER_SLUGGER_C; i <= AWARD_SILVER_SLUGGER_OF; ++i) {
            int winners = 1;
            if (i == AWARD_SILVER_SLUGGER_OF)
                winners = 3;
            for (place = 0; place < winners; ++place) {
                CountAward(database, HONOR_SILVER_SLUGGER, fn_80077BC4(database, fn_8053FED8(awards, i, 0, place)));
                CountAward(database, HONOR_SILVER_SLUGGER, fn_80077BC4(database, fn_8053FED8(awards, i, 1, place)));
            }
        }
        for (i = AWARD_GOLD_GLOVE_P; i <= AWARD_GOLD_GLOVE_OF; ++i) {
            int winners = 1;
            if (i == AWARD_GOLD_GLOVE_OF)
                winners = 3;
            for (place = 0; place < winners; ++place) {
                CountAward(database, HONOR_GOLD_GLOVE, fn_80077BC4(database, fn_8053FED8(awards, i, 0, place)));
                CountAward(database, HONOR_GOLD_GLOVE, fn_80077BC4(database, fn_8053FED8(awards, i, 1, place)));
            }
        }
    } else {
        int wins = 0;
        cPlayoffSeries series[12];
        int count = fn_805559D4(0, series, 12, kTeamLevelMajor);
        for (i = 0; i < count; ++i) {
            if (fn_805564DC(&series[i]))
                CountAward(database, HONOR_DIVISION_SERIES, fn_8055645C(&series[i], &wins));
        }
        if (fn_8057CE00(kTeamLevelMajor) > 0) {
            int count = fn_805559D4(1, series, 12, kTeamLevelMajor);
            for (i = 0; i < count; ++i) {
                if (fn_805564DC(&series[i]))
                    CountAward(database, HONOR_LEAGUE_SERIES, fn_8055645C(&series[i], &wins));
            }
        }
        if (fn_8057CE00(kTeamLevelMajor) > 1) {
            int count = fn_805559D4(2, series, 12, kTeamLevelMajor);
            for (i = 0; i < count; ++i) {
                if (fn_805564DC(&series[i]))
                    CountAward(database, HONOR_WORLD_SERIES, fn_8055645C(&series[i], &wins));
            }
        }
        if (fn_8057CE00(kTeamLevelAAA) > 1) {
            int count = fn_805559D4(2, series, 12, kTeamLevelAAA);
            for (i = 0; i < count; ++i) {
                if (fn_805564DC(&series[i]))
                    CountAward(database, HONOR_AAA_TITLE, fn_8055645C(&series[i], &wins));
            }
        }
        if (fn_8057CE00(kTeamLevelAA) > 1) {
            int count = fn_805559D4(2, series, 12, kTeamLevelAA);
            for (i = 0; i < count; ++i) {
                if (fn_805564DC(&series[i]))
                    CountAward(database, HONOR_AA_TITLE, fn_8055645C(&series[i], &wins));
            }
        }
        if (fn_8057CE00(kTeamLevelA) > 1) {
            int count = fn_805559D4(2, series, 12, kTeamLevelA);
            for (i = 0; i < count; ++i) {
                if (fn_805564DC(&series[i]))
                    CountAward(database, HONOR_A_TITLE, fn_8055645C(&series[i], &wins));
            }
        }
    }
}

// Adds one honor (an HONOR_ value) to the organization a club belongs to.
void cSeason::CountAward(cDatabaseTableManager* manager, int honor, unsigned int team)
{
    unsigned int organization = fn_80075948(manager, team);
    manager->WriteSecondaryPayloadIntByKey(honor, organization,
                                           manager->ReadSecondaryPayloadIntByKey(honor, organization) + 1);
}
