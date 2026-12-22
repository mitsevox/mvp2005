// runneraiprivate.h: the runner AI's private side. The folder is runneraiprivate.cpp's (EA's path
// string); this header's own path is not in the binary.
// In progress: only what the matched functions use is declared.
#ifndef RUNNERAIPRIVATE_H
#define RUNNERAIPRIVATE_H

#include "common/ai/general/countdown.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/runner/runassignment.h"
#include "common/ai/runner/runattrib.h"
#include "common/animation/chooser.h"
#include "gc/exception/floatcolor.h"

class cRunnerAI;
class cRunnerAIPrivate;
class cFielderAI;

// How far from first, second and third base the runner there stands for their first lead, eight feet
// or so off, and for the longer one they take as the pitcher throws.
static const COORD3 kInitialLeads[3] = {
    { 96.0f, 0.0f, 0.0f },
    { 48.0f, 0.0f, -144.0f },
    { -96.0f, 0.0f, -72.0f },
};
static const COORD3 kSecondaryLeads[3] = {
    { 168.0f, 0.0f, 0.0f },
    { 48.0f, 0.0f, -216.0f },
    { -168.0f, 0.0f, -72.0f },
};

// Phases used by the runner AI, numbered by the play-phase name table.
enum eRunPhase {
    RUNPHASE_NONE = 0,
    RUNPHASE_STARTPLAY = 1,
    RUNPHASE_PREPITCH = 2,
    RUNPHASE_PICKOFF = 3,
    RUNPHASE_WINDUP = 4,
    RUNPHASE_PITCHINAIR = 5,
    RUNPHASE_BALLINPLAY = 6,
    RUNPHASE_FOULBALL = 7,
    RUNPHASE_ENDPITCH = 8,
    RUNPHASE_ENDPLAY = 9,
    RUNPHASE_COUNT = 10
};

// How the runners read the ball in play, numbered by the ball read name table.
enum eBallRead {
    BALLREAD_UNCLASSIFIED = 0, // not read yet
    BALLREAD_OBVIOUSHR = 1,    // a home run: everyone runs home
    BALLREAD_TWOOUT = 2,       // two out, so they run on anything
    BALLREAD_OBVIOUSFOUL = 3,  // foul: back to the base
    BALLREAD_FORCETAGUP = 4,   // back to the base, found while reading the flight
    BALLREAD_OBVIOUSMISS = 5,  // no one will catch it
    BALLREAD_MISS = 6,         // a fielder comes up short
    BALLREAD_NEARMISS = 7,     // a fielder comes up only just short
    BALLREAD_NOSOLUTION = 8,   // just hit, and the fielders have not settled who goes after it
    BALLREAD_CAUGHT = 9        // it will be caught
};

// Why a runner had better not try for the next base, numbered by the play ahead name table. No code
// sets the third and the last.
enum ePlayAhead {
    PLAYAHEAD_UNCLASSIFIED = 0,    // no play ahead of them
    PLAYAHEAD_HELD_CLOSE = 1,      // a fielder has the ball in the infield or by the base
    PLAYAHEAD_PLAY_BASE = 2,
    PLAYAHEAD_CLOSE_PLAY = 3,      // a fielder has it at the base, and it would be close
    PLAYAHEAD_THROW_2_PITCHER = 4, // it is on its way to the pitcher
    PLAYAHEAD_TIME_REMAINING = 5,  // a throw to a fielder near the mound is about to get there
    PLAYAHEAD_TO_INFIELDER = 6,    // one infielder throws it to another close by
    PLAYAHEAD_NEAR_FIELDER = 7,    // it rolls slowly near a fielder
    PLAYAHEAD_THROW_2_BASE = 8,    // it is thrown to the base they round, or to the one after
    PLAYAHEAD_TIME_2_BASE = 9
};

// The following base, capped at home (3).
int NextBase(int base);

bool IsBaseMove(int move);

// A whole number from 0 to range - 1 from the scene's generator.
static inline int RandomInt(cRandomGenerator* generator, unsigned int range, const char* file, int line) {
    return generator->Random(range, file, line);
}

// The runners queued during a play for an injury roll, in four lists by what queued them; lives at
// +0x4 of the runner AI's private object. Each list is indexed by slot - 9 and holds the player or
// 0.
class cInjuryChecks {
public:
    cPlayer* mPastNextBase[4];  // 0x00 runners heading past their next base; rolled only when
                                //      mPhase is 6
    cPlayer* mMoveHigh[4];      // 0x10 runners whose mInt5B4 was 14..16
    cPlayer* mFielderPlay[4];   // 0x20 runners the fielder code queued through the runner AI
    cPlayer* mMoveLow[4];       // 0x30 runners whose mInt5B4 was 11..13
    int mPhase;                 // 0x40 the phase the runner AI last passed in; 6 after Clear

    cInjuryChecks();
    void Reset();
    void Clear();
    void SetPhase(int phase);
    void AddPastNextBase(cPlayer* runner);
    void AddMove(cPlayer* runner, int range);
    void AddFielderPlay(cPlayer* runner);
    void Roll();
    void AddByMove(cPlayer* runner);
};

// The base each runner is heading to, taken once early in a play and kept for three seconds after
// Start; lives at +0x9C of the runner AI's private object. Runners are indexed 0..3 like
// cRunAttrib's; bases are 0 first, 1 second, 2 third, 3 home.
class cBaseSnapshot {
public:
    float mStartTime;            // 0x00 seconds of the scene's frame count at Start; -1 before
    int mBase[4];                // 0x04 each runner's next base when taken; -1 for none
    cTPScene* mScene;            // 0x14 the scene whose frame count times the window
    cRunnerAIPrivate* mOwner;    // 0x18 the runner AI's private object holding this snapshot
    int mTaken;                  // 0x1C nonzero once the bases are taken

    cBaseSnapshot(cTPScene* scene, cRunnerAIPrivate* owner);
    void Reset();
    void Start();
    void CaptureBases();
    bool IsValid();
    bool ShouldKeepAdvance(cPlayer* runner);
    bool ShouldKeepUnblockedAdvance(cPlayer* runner);
    void Clear();
    int GetBase(cPlayer* runner);
};

// One runner's steal on this pitch, in cSteals. The class name is ours.
class cStealRecord {
public:
    int mStolen;        // 0x00 nonzero once message 0x5F, the stolen base, went to the scene
    int mNotified;      // 0x04 nonzero once message 0x5E went to the scene for this runner
    cPlayer* mRunner;   // 0x08 the runner once they break; 0 before
    int mUnkC;          // 0x0C destination base recorded for the move; -1 when clear
    cCountdown mDelay;  // 0x10 the jump: frames from the windup until the runner may break

    // An empty record.
    void Clear() {
        mNotified = 0;
        mStolen = 0;
        mRunner = 0;
        mUnkC = -1;
        mDelay.Clear();
    }
};

// The runners stealing on this pitch (0x6C bytes, at +0x124 of the runner AI's private object): at
// the windup each runner rolls a jump delay; once it runs out a runner who goes is recorded here and
// a message (0x5E) goes to the scene. Records are indexed by slot - 9; the batter-runner's (0) is
// cleared only when built. The class name is ours.
class cSteals {
public:
    cTPScene* mScene;            // 0x00 the scene the runners play in
    int mAnyBroke;               // 0x04 nonzero once a runner has broken this pitch
    cStealRecord mRecords[4];    // 0x08

    cSteals(cTPScene* scene);
    virtual ~cSteals() {}        // vptr at 0x68
    int HasAnyBroken() { return mAnyBroke; }
    // Whether others are stealing on this pitch while this runner isn't.
    bool IsLeftBehind(cPlayer* runner) { return mAnyBroke && !IsStealInProgress(runner); }
    bool IsDelayOver(cPlayer* runner);
    void StartDelay(cPlayer* runner, float seconds);
    void UpdateDelay(cPlayer* runner);
    void ResetRunner(int i);
    void Reset();
    bool IsStealing(cPlayer* runner);
    bool IsStealInProgress(cPlayer* runner);
    cPlayer* GetRunnerStealingTo(int base);
    void EndPlay();
    void FinishSteal(cPlayer* runner, int base, bool safe);
    void RefreshActiveSteals();
    void SetDestination(cPlayer* runner, int base);
    void RecordBreak(cPlayer* runner);
    void NotifyBreak(cPlayer* runner);
    void UpdateTrailingSteal(cPlayer* runner);
};

// One runner's assignment, in cRunAssignments. The class name is ours.
class cRunAssignment {
public:
    int mState;           // 0x0 the runner state assigned (STATIONARY, LEADOFFADV, ...); 0 for none
    int mLeadSteps;       // 0x4 lead steps taken: up one per completed advance, down one per retreat
    int mStartLeadSteps;  // 0x8 mLeadSteps as it stood when the play began
};

// What each runner is assigned to do (0x3C bytes, at +0x190 of the runner AI's private object), and
// how far each has led off. Runners are indexed by slot - 9. The class name is ours, from its debug
// strings ("SetState RUNASSIGNMENT_LEADOFFADV").
class cRunAssignments {
public:
    int mUnk0;                    // 0x00 unknown use: cleared with the records and at a play's start
    int mPickoffs;                // 0x04 pickoff throws made before this pitch; the windup zeroes it
    int mUnk8;                    // 0x08 unknown use: cleared with the records
    cRunAssignment mRunners[4];   // 0x0C

    cRunAssignments();
    void SetStartLeadSteps(int slot, int steps);
    void Clear();
    void ClearRunner(int i);
    void StartPlay();
    void Log(int i, const char* text);
    void CompleteLead(cPlayer* runner, int style);
    // Returns whether the request posted a lead-off event.
    bool SetState(cPlayer* runner, int state);
    int GetState(cPlayer* runner);
    int GetLeadSteps(cPlayer* runner);
    int GetIndex(int slot);
    int GetStartLeadSteps(int i);
    int GetLeadSteps(int i);
    void CountPickoff() { mPickoffs++; }
    int GetPickoffs() { return mPickoffs; }
};

// Lead tuning kept at private offset +0xBC and initialized by 0x80268E38. In progress: the
// four values per runner and the seven fallback rates are visible to callers.
class cRunnerLeadTuning {
public:
    float mValues[4][4];            // 0x00 seconds each runner (slot - 9) needs to reach each base
    int mUnk40;                     // 0x40 cleared by the constructor
    cRunnerAIPrivate* mOwner;        // 0x44 supplies the current runner list
    int mUnk48;                     // 0x48 initialized to -1
    float mDefaults[7];             // 0x4C fallback values indexed by situation

    cRunnerLeadTuning(cRunnerAIPrivate* owner);
    float GetDefault(int situation);
    void SetDefaults();
    // Both callers supply two trailing words whose original types are unresolved. This query
    // ignores them.
    float GetValue(int base, int slot, unsigned int, int);
    void ClearValues(int slot);
    void UpdateValues(int slot, cPlayer* runner);
    void RefreshValues();
};

// The catch the runners are waiting on, as the fielding AI predicts it (0x1C bytes). The class name
// is ours.
class cRunnerCatchEstimate {
public:
    int mReady;         // 0x00 nonzero once the prediction has been asked for on this play
    cPlayer* mFielder;  // 0x04 the fielder expected to reach the ball; 0 for none
    COORD3 mPoint;      // 0x08 where they reach it
    float mTime;        // 0x14 when they reach it
    int mUnk18;         // 0x18 set when that fielder has no catch with request flag 12

    // No prediction yet.
    void Clear() {
        mUnk18 = 0;
        mReady = 0;
        mFielder = 0;
        mPoint = gZeroCoord3;
        mTime = 0.0f;
    }
};

// The runner's view of the scene used for fielding and ball estimates, embedded at +0x48.
// In progress: the cached pointers and per-base estimate records are declared.
class cRunnerFieldContext {
public:
    struct BaseEstimate {
        float mTime;            // 0x00 fielding estimate for this base
        int mReady;             // 0x04 nonzero after the estimate has been cached
    };

    cTPScene* mScene;          // 0x00 scene supplied at construction
    cRunnerAIPrivate* mOwner;  // 0x04 private runner AI that embeds the field context
    cAIManager* mManager;      // 0x08 cached scene AI manager
    cRunnerAI* mRunnerAI;      // 0x0C cached runner AI
    cFielderAI* mFielder;      // 0x10 cached fielding AI
    cBallActor* mBall;          // 0x14 cached scene ball
    BaseEstimate mBaseEstimates[4]; // 0x18 cached fielding estimates by base
    cRunnerCatchEstimate mCatch;    // 0x38 the catch the runners wait on

    cRunnerFieldContext(cTPScene* scene, cRunnerAIPrivate* owner);
    void RefreshScenePointers();
    void ClearFieldingEstimates();
    float GetFieldingEstimate(int base);
    float ComputeFieldingEstimate(int base);
    float GetReleaseTime(int base);
    void UpdateFieldingEstimateContext();
    bool IsCodeSixBallInPlay();
    bool HasBallHandlerInSlots6To8();

    void FinishRunnerAssignmentUpdate();
    bool HasRunnerPastSlotBase();
    float GetScaledRunnerSpeed(cPlayer* runner, float scale);
    int Unk802665DC(int lead, int runners, int situation);
    int GetRunnerMoveIdForFielder();
    int WillFlyBallBeCaught();
    int GetBaseNearBall();
    void GetSecondBaseCover(cPlayer** fielder, float* distanceSquared);
    cPlayer* GetSelectedFielder(COORD3* point, float* time);
    int FindFielderBaseInRange(float distance);
    bool IsLongHit();
    float EstimateBallTravelTime(cPlayer* runner);
    bool IsFielderNearBase(int base, cPlayer** fielder, float distanceSquared);
    bool Unk8026774C(COORD3 position, float distance);
    cPlayer* GetFielderToWatch();
    bool GetBallFieldingPoint(COORD3* point);
    float GetFielderTravelTime(COORD3* point);
};

// Three candidate bases and their estimates for one runner. In progress: the meaning of
// the word at +8 and the exact units of the three estimates are unresolved.
class cRunnerBaseOptions {
public:
    // Whether an option is still open, and what closed it.
    struct Status {
        int mEnabled;      // +0x00 consulted before evaluating an option
        int mState;        // +0x04 state assigned by the filters
        void Set(int enabled, int state) { mEnabled = enabled; mState = state; }
        // The same, but an option at state 2 stays as it is.
        void Change(int enabled, int state) {
            if (mState != 2)
                Set(enabled, state);
        }
        bool IsEnabled() const { return mEnabled == 1; }
        int GetEnabled() const { return mEnabled; }
        int GetState() const { return mState; }
    };
    struct Option {
        Status mStatus;    // +0x00 still open or not
        int mUnk08;       // +0x08 cleared when building options
        int mBase;         // +0x0C base represented by this option
        float mEstimates[3]; // +0x10 three measurements for this base
    };
    cRunnerAIPrivate* mOwner; // +0x00 owns the runner's base snapshot
    Option mOptions[3];      // +0x04
    cPlayer* mRunner;         // +0x58 runner whose options are being evaluated
    cRunnerCommand* mCommand; // +0x5C active command refined by the option evaluator

    cRunnerBaseOptions(cRunnerAIPrivate* owner, cPlayer* runner, cRunnerCommand* command);
    int FindOption(int base);
    void ExcludeOccupiedBases();
    void ApplyBaseSnapshot();
    bool IsThrowSlower(Option* option, cPlayer* runner, cPlayer* receiver);
    void ApplyThrowReceiver();
    bool ApplyUserMove();
    void ChooseBase(int* base);
    void ChooseBestOption(cRunnerCommand* command, cRunAttrib* attributes);
    // The time to spare at a base, with and without what the runner allows for; 0 when no option
    // covers it.
    float GetMargin(int base) {
        int i = FindOption(base);
        return i >= 0 ? mOptions[i].mEstimates[2] : 0.0f;
    }
    float GetPlainMargin(int base) {
        int i = FindOption(base);
        return i >= 0 ? mOptions[i].mEstimates[1] - mOptions[i].mEstimates[0] : 0.0f;
    }
};

// The per-runner table at +0x2E8 tracks six entries per runner for the current play.
class cRunnerTable {
public:
    struct Entry {
        int mBase;      // 0x0 the base the runner was given
        float mTime;    // 0x4 the scene's time in seconds
        int mReason;    // 0x8 why: an eRunReason
    };
    Entry mEntries[4][6];       // 0x000
    int mCount[4];              // 0x120 entries occupied in each group
    cTPScene* mScene;           // 0x130 scene supplying runners by slot

    cRunnerTable(cTPScene* scene) {
        mScene = scene;
        ClearRunnerRecords(-1.0f);
    }
    void ClearRunnerRecords(float);
    // Meant to note that the runner in slot was given base for a reason at a time.
    void Add(int slot, int reason, float time, int base);
};

// The base and its companion value for each baserunner, indexed by slot less nine.
class cRunnerBaseCache {
public:
    int mBase[4];      // 0x00 initialized to -1
    int mUnk10[4];     // 0x10 cleared with the bases

    cRunnerBaseCache();
    void Clear();
    int GetBase(cPlayer* runner);
    int GetBase(int slot);
    void SetBase(cPlayer* runner, int base);
    void SetUnk10(int slot, int value);
    int GetUnk10(int slot);
    void SetBase(int slot, int base);
};

// The four commands tracked by slot.
class cRunnerCommands {
public:
    cRunnerAIPrivate* mOwner;
    cRunnerCommand mRecords[4];

    void Reset(cRunnerAIPrivate* owner);
    void Clear(int slot);
    void Accept(cRunnerCommands* wanted);
    cRunnerCommand* Get(int slot);
};

// An empty object built twice in the private object. The class name is a placeholder: its constructor
// (0x8026A10C) does nothing.
class cRunnerUnkA10C {
public:
    cRunnerUnkA10C();
};

// One of the private object's four coloured records. In progress: only the last word is written by
// code read so far.
struct cRunnerColorRecord {
    int mUnk0;          // 0x00 unknown use
    int mUnk4;          // 0x04 unknown use
    cFloatColor mColor; // 0x08
    int mUnk18;         // 0x18 unknown use
};

// The runner AI's private object (0x548 bytes, its vtable 0x806617E8 holds only the destructor).
// Its constructor sets the vtable after the first four parts, so those are bases.
// In progress: only the members reconstructed code reads or builds are declared.
class cRunnerAIPrivate : public cRunnerUnkA10C,      // 0x000
                         public cInjuryChecks,       // 0x004
                         public cRunnerFieldContext, // 0x048
                         public cBaseSnapshot {      // 0x09C
public:
    // The runners on the bases, in the order they are kept.
    int GetRunnerCount() { return mRunnerCount; }
    cPlayer* GetRunner(int i) { return mRunners[i]; }

    cRunnerLeadTuning mLeadTuning;  // 0x0BC lead values for the current runners
    cSteals mSteals;               // 0x124
    cRunAssignments mRunAssignments;  // 0x190
    cRunnerBaseCache mBaseCache;    // 0x1CC the runner's base and companion word for each slot
    cTPScene* mScene;              // 0x1EC the scene the runners play in
    cRunnerAI* mRunnerAI;          // 0x1F0 public runner AI owning this state
    cAIManager* mManager;          // 0x1F4 the manager passed to the constructor
    cFielderAI* mFieldingAI;       // 0x1F8 copied from the manager at the start of a play
    int mPhase;                    // 0x1FC the current play phase
    int mPreviousPhase;            // 0x200 the prior play phase saved by SetPhase
    cRunnerCommands mCommands;     // 0x204 recorded commands for the four runner slots
    cRunnerTable mRunnerTable;      // 0x2E8 per-runner table built and cleared on restart
    int mUnk41C;                   // 0x41C cleared at reset
    int mPickoffBase;              // 0x420 base involved in the pickoff, or -1
    cCountdown mPickoffDelay;      // 0x424 frame countdown started by the pickoff handler
    cCountdown mEndPitchDelay;     // 0x42C started when the pitch ends in flight
    cPlayer* mSelectedRunner;     // 0x434 the runner selected by player input
    cPlayer* mRunners[4];         // 0x438 the runner list in play order
    int mRunnerCount;             // 0x448 how many of mRunners are in use
    unsigned int mPlayFlags;      // 0x44C includes the umpire's ball-put-in-play flag
    int mUnk450[4];               // 0x450 1 when the user has told the runner (slot - 9) to hold
    cRunnerUnkA10C mUnk460;       // 0x460 an empty object
    int mOuts;                    // 0x464 outs when the play began
    cRunAttrib mRunAttrib;         // 0x468
    int mBallRead;                // 0x4BC how the runners read the ball in play: an eBallRead
    float mDecideTime;            // 0x4C0 the scene time at which they decide on an unsure read
    int mPlayAhead[4];            // 0x4C4 why the runner (slot - 9) holds back: an ePlayAhead
    cRunnerColorRecord mUnk4D4[4]; // 0x4D4 one record per runner

    cRunnerAIPrivate(cRunnerAI* owner, cAIManager* manager, cTPScene* scene);
    virtual ~cRunnerAIPrivate();

    void SetPhase(int phase);
    void GetNextTwoBases(int base, int* next, int* following);
    cPlayer* FindRunnerForBase(int slot, int base);
    cPlayer* FindRunnerForBase(int slot, int base, int afterSlot);
    bool IsRunnerExcludedFromBaseSearch(cPlayer* runner);

    cPlayer* GetPlayer(int slot);
    cPlayer* GetRunnerAhead(int slot);
    cPlayer* GetRunnerBehind(int slot);

    void ClearRunnerList();
    void BuildRunnerList();
    void ResetRunnersOnBase();
    void RestoreRunnersFromRoster();
    void ResetRunnerOnBase(cPlayer* runner, bool slot);
    void RollStealDelays();
    void SetPlayAhead(cPlayer* runner, int value);
    void ClearPlayAhead();
    cPlayer* GetSelectedRunner();
    void Update();
    void UpdateRunnerPlayFlag(int settled);
    void UpdateLeads(cRunnerCommands* commands, int phase);
    void UpdateLiveBall(cRunnerCommands* commands);
    void UpdateFoulBall(cRunnerCommands* commands);
    void UpdateReturn(cRunnerCommands* commands, int phase);
    void UpdatePickoff(cRunnerCommands* commands);
    void StartLeadRetreat(cPlayer* runner, cRunnerCommand* command, int steps, int cancelled);
    void RunLiveBall(cRunnerCommand* command, int* settled);
    void Unk80265A80();
    void RestoreRunnerToBase(cPlayer* runner);
    void NotifyPossiblePlayEnd();
    void NotifyPossiblePlayRestart();
    void StartPlay();
    void RemoveRunner(cPlayer* runner);
    void Unk8025E55C(cPlayer* runner);
    int GetPlayAhead(cPlayer* runner);
    void Reset();
    void Restart();
    void Unk80265858();
    void Unk80265EA4();
    void Unk80265878(const void*);
    void Unk8026587C();
    void AddCurrentBatter();
    void ClearPlay();
    void FinishLead(cPlayer* runner);
    void PruneRunnerList();
    bool IsPlayAhead(cPlayer* runner);
    void NotePlayAhead(cPlayer* runner);
    void ChooseGroundBallBase(cPlayer* runner, cRunnerCommand* command);
    int ReadFlyBall(cPlayer* runner, cRunnerCommand* command, float* decideAt);
    void RunOnContact(cPlayer* runner, cRunnerCommand* command);
    void LeadOnFlyBall(cRunnerCommand* command, int base, float spare);
    void RunOnFlyBall(cPlayer* runner, cRunnerCommand* command, bool caught);
    void RunBatterOnFlyBall(cPlayer* batter, cRunnerCommand* command);
    void RunFlyBall(cPlayer* runner, cRunnerCommand* command);
    void RunOnTwoOutFlyBall(cPlayer* runner, cRunnerCommand* command);
    void RereadFlyBall(cPlayer* runner, cRunnerCommand* command);
    void RunOnBallInAir(cPlayer* runner, cRunnerCommand* command);
    void AfterRunnerEventUpdate(cRunnerCommands* commands);
    void SetFoulOrEndPlayPhase(int phase);
    void ResetActiveRunnerCommands();
    void CompleteLeadCommand(cPlayer* runner, int style);
    float GetStealSpeedTuning(cPlayer* runner);
    bool IsNextRunnerClose(int i);
    bool IsPreviousRunnerClose(int i);
    void ApplyLeadSteps();
    bool ReadLeadControls(int* advanceSelected, int* retreatSelected, int* advanceAll,
                          int* retreatAll);
    void SteerLeads(cPlayer* selected);
    void SelectRunnerFromInset();
    void ApplyStealStrategy();
    void UpdateUserControl(int phase, cRunnerCommands* commands);
    int GetSlideForStick(float angle, float push);
    void SteerSlide(int phase, cRunnerCommands* commands);
    bool GetThrowReceiver(cPlayer** receiver);
    void StartCommandAction(cRunnerCommand* command, cPlayer* runner);
    void CutOffTurn(cPlayerAction* action, cPlayer* runner);
    float GetComputerAllowance(cPlayer* runner, int base);
    bool StartRequestedAdvance(cPlayer* runner, cRunnerCommand* command);
    bool StartUserRetreat(cRunnerCommand* command);
    void StartInitialLead(cRunnerCommand* command, cPlayer* runner);
    COORD3 GetLeadSpot(int phase, int slot);
    void SetLeadTarget(cRunnerCommand* command, int phase, int slot);
    void UpdateSelectedRunner();
    void UpdateBallWatch();
    void UpdateBatterBases();
    void UpdateTagUp(cPlayer* runner, cRunnerCommand* command);
    void UpdateLeadOff(cPlayer* runner, cRunnerCommand* command, int* settled);
    void UpdateFollowingRunners(cRunnerCommands* commands, int* settled, int phase);
    bool EstimatePlay(cPlayer* runner, int base, float* runTime, float* fieldTime, float* margin,
                      int careful);
    void GetCaution(cPlayer* runner, int base, float* caution);
    void KeepRunnersApart(cRunnerCommands* commands, int phase);
    bool GetGroundBallCaution(cPlayer* runner, int base, float* allowance, int* unknown);
    float GetRiskAllowance(cPlayer* runner, int base, int nextOut);
    int ChooseSlide(cRunnerCommand* command, float margin);
    void ChooseArrival(cRunnerCommand* command, float margin);
    void StartSteal(cRunnerCommand* command, int base);
    bool IsRunningOnPitch(cPlayer* runner);
    void UpdatePitchRunner(cRunnerCommand* command, int phase);
    void SteerAllRunners(int phase);
    void SteerSelectedRunner(int phase);
    int FinishCommand(cPlayer* runner, cRunnerCommand* command, int* settled);
    void ChooseMove(cRunnerCommand* command, float margin);
    void ChooseCloserBase(cPlayer* runner, cRunnerCommand* command);
    void NotifyCommandChanges(cRunnerCommands* commands);
};

#endif
