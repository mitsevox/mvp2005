// runneraiprivate.h: the runner AI's private side. The folder is runneraiprivate.cpp's (EA's path
// string); this header's own path is not in the binary.
// In progress: only what the matched functions use is declared.
#ifndef RUNNERAIPRIVATE_H
#define RUNNERAIPRIVATE_H

#include "common/ai/general/countdown.h"
#include "common/ai/runner/runattrib.h"
#include "common/animation/chooser.h"

class cRunnerAI;
class cRunnerAIPrivate;
class cFielderAI;
class cRunnerCommand;

// Phases used by the runner AI, numbered by the play-phase name table.
enum eRunPhase {
    RUNPHASE_STARTPLAY = 1,
    RUNPHASE_PREPITCH = 2,
    RUNPHASE_PICKOFF = 3,
    RUNPHASE_WINDUP = 4,
    RUNPHASE_PITCHINAIR = 5,
    RUNPHASE_BALLINPLAY = 6,
    RUNPHASE_FOULBALL = 7,
    RUNPHASE_ENDPITCH = 8,
    RUNPHASE_ENDPLAY = 9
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
    cScene* mScene;              // 0x14 the scene whose frame count times the window
    cRunnerAIPrivate* mOwner;    // 0x18 the runner AI's private object holding this snapshot
    int mTaken;                  // 0x1C nonzero once the bases are taken

    cBaseSnapshot(cScene* scene, cRunnerAIPrivate* owner);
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
    int mUnk0;          // 0x00 unknown use: only cleared
    int mNotified;      // 0x04 nonzero once message 0x5E went to the scene for this runner
    cPlayer* mRunner;   // 0x08 the runner once they break; 0 before
    int mUnkC;          // 0x0C destination base recorded for the move; -1 when clear
    cCountdown mDelay;  // 0x10 the jump: frames from the windup until the runner may break

    // An empty record.
    void Clear() {
        mNotified = 0;
        mUnk0 = 0;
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
    cScene* mScene;              // 0x00 the scene the runners play in
    int mAnyBroke;               // 0x04 nonzero once a runner has broken this pitch
    cStealRecord mRecords[4];    // 0x08

    cSteals(cScene* scene);
    virtual ~cSteals() {}        // vptr at 0x68
    bool IsDelayOver(cPlayer* runner);
    void StartDelay(cPlayer* runner, float seconds);
    void UpdateDelay(cPlayer* runner);
    void ResetRunner(int i);
    void Reset();
    bool IsStealing(cPlayer* runner);
    bool IsStealInProgress(cPlayer* runner);
    cPlayer* GetRunnerStealingTo(int base);
    void EndPlay();
    void Unk80268228(cPlayer* runner, int base, bool);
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
    void CountPickoff() { mPickoffs++; }
    int GetPickoffs() { return mPickoffs; }
};

// Lead tuning kept at private offset +0xBC and initialized by 0x80268E38. In progress: the
// four values per runner and the seven fallback rates are visible to callers.
class cRunnerLeadTuning {
public:
    float mValues[4][4];            // 0x00 values indexed by runner slot and kind
    int mUnk40;                     // 0x40 cleared by the constructor
    cRunnerAIPrivate* mOwner;        // 0x44 supplies the current runner list
    int mUnk48;                     // 0x48 initialized to -1
    float mDefaults[7];             // 0x4C fallback values indexed by situation

    cRunnerLeadTuning(cRunnerAIPrivate* owner);
    float GetDefault(int situation);
    void SetDefaults();
    // Both callers supply two trailing words whose original types are unresolved. This query
    // ignores them.
    float GetValue(int kind, int slot, unsigned int, int);
    void ClearValues(int slot);
    void UpdateValues(int slot, cPlayer* runner);
    void RefreshValues();
};

// The runner's view of the scene used for fielding and ball estimates, embedded at +0x48.
// In progress: the cached pointers and per-base estimate records are declared.
class cRunnerFieldContext {
public:
    struct BaseEstimate {
        float mTime;            // 0x00 fielding estimate for this base
        int mReady;             // 0x04 nonzero after the estimate has been cached
    };

    cScene* mScene;            // 0x00 scene supplied at construction
    cRunnerAIPrivate* mOwner;  // 0x04 private runner AI that embeds the field context
    cAIManager* mManager;      // 0x08 cached scene AI manager
    cRunnerAI* mRunnerAI;      // 0x0C cached runner AI
    cFielderAI* mFielder;      // 0x10 cached fielding AI
    cBallActor* mBall;          // 0x14 cached scene ball
    BaseEstimate mBaseEstimates[4]; // 0x18 cached fielding estimates by base
    int mUnk38;                // 0x38 cleared with the fielding estimates
    cPlayer* mUnk3C;           // 0x3C cached player consulted by the field estimate
    COORD3 mUnk40;             // 0x40 reference coordinate cleared with the estimates
    float mUnk4C;              // 0x4C cleared with the fielding estimates
    int mUnk50;                // 0x50 cleared with the fielding estimates

    cRunnerFieldContext(cScene* scene, cRunnerAIPrivate* owner);
    void RefreshScenePointers();
    void ClearFieldingEstimates();
    float GetFieldingEstimate(int base);
    float ComputeFieldingEstimate(int base);
    void UpdateFieldingEstimateContext();
    bool IsCodeSixBallInPlay();
    bool HasBallHandlerInSlots6To8();

    void FinishRunnerAssignmentUpdate();
    bool HasRunnerPastSlotBase();
    float GetScaledRunnerSpeed(cPlayer* runner, float scale);
    int Unk802665DC(int lead, int runners, int situation);
    int GetRunnerMoveIdForFielder();
    cPlayer* GetSelectedFielder(COORD3* point, float* time);
    int FindFielderBaseInRange(float distance);
    bool IsLongHit();
    float EstimateBallTravelTime(cPlayer* runner);
    bool IsFielderNearBase(int base, cPlayer** fielder, float distanceSquared);
    bool Unk8026774C(const COORD3& position, float distance);
};

// Three candidate bases and their estimates for one runner. In progress: the meaning of
// the word at +8 and the exact units of the three estimates are unresolved.
class cRunnerBaseOptions {
public:
    struct Option {
        int mEnabled;      // +0x00 consulted before evaluating an option
        int mState;        // +0x04 state assigned by the filters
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
};

// The per-runner table at +0x2E8 tracks six entries per runner for the current play.
class cRunnerTable {
public:
    struct Entry {
        int mUnk0;
        float mUnk4;
        int mUnk8;
    };
    Entry mEntries[4][6];       // 0x000
    int mCount[4];              // 0x120 entries occupied in each group
    cScene* mScene;             // 0x130 scene supplying runners by slot

    void ClearRunnerRecords(float);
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

// The 0x38-byte command for a runner. In progress: some state and timing codes are unmodeled.
class cRunnerCommand {
public:
    int mUnk0;
    int mState;
    int mUnk08;         // 0x08 cleared to 4 at reset
    int mBase;          // 0x0C destination for the command, or -1
    cPlayer* mRunner;   // 0x10 runner for this command
    cPlayerAction* mAction; // 0x14 action queued by this command
    float mUnk18;       // 0x18 cleared to -1.0 at reset
    float mUnk1C;       // 0x1C cleared to -1.0 at reset
    int mUnk20;         // 0x20 checked for values 2 and 3 by the base-command query
    int mUnk24;         // 0x24 cleared at reset
    COORD3 mTarget;     // 0x28 position passed to the movement goal
    int mUnk34;         // 0x34 cleared at reset

    void SetState(int state, const char*, int);

    // No movement asked for.
    void Clear() {
        mUnk08 = 4;
        mBase = -1;
        mState = 0;
        mAction = 0;
        mUnk18 = -1.0f;
        mUnk1C = -1.0f;
        mUnk20 = 6;
        mUnk24 = 0;
        mTarget = gZeroCoord3;
        mRunner = 0;
        mUnk0 = 0;
        mUnk34 = 0;
    }
};

// The four commands tracked by slot.
class cRunnerCommands {
public:
    cRunnerAIPrivate* mOwner;
    cRunnerCommand mRecords[4];

    void Reset(cRunnerAIPrivate* owner);
    void Clear(int slot);
    cRunnerCommand* Get(int slot);
};

// The runner AI's private object (0x548 bytes, its vtable 0x806617E8 holds only the destructor).
// In progress: only the members reconstructed code reads or builds are declared.
class cRunnerAIPrivate {
public:
    // The runners on the bases, in the order they are kept.
    int GetRunnerCount() { return mRunnerCount; }
    cPlayer* GetRunner(int i) { return mRunners[i]; }

    char mPad000[0x4];             // 0x000 layout unknown
    cInjuryChecks mInjuries;       // 0x004
    cRunnerFieldContext mFieldContext;  // 0x048 the scene view used by field estimates
    cBaseSnapshot mBases;          // 0x09C
    cRunnerLeadTuning mLeadTuning;  // 0x0BC lead values for the current runners
    cSteals mSteals;               // 0x124
    cRunAssignments mRunAssignments;  // 0x190
    cRunnerBaseCache mBaseCache;    // 0x1CC the runner's base and companion word for each slot
    cScene* mScene;                // 0x1EC the scene the runners play in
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
    int mUnk450[4];               // 0x450 values indexed by runner slot - 9
    char mPad460[4];              // 0x460 layout unmodeled
    int mUnk464;                  // 0x464 cleared at reset
    cRunAttrib mRunAttrib;         // 0x468
    int mUnk4BC;                   // 0x4BC cleared at reset
    float mUnk4C0;                 // 0x4C0 cleared at reset
    int mUnk4C4[4];               // 0x4C4 one value per runner, indexed by slot - 9
    char mPad4D4[0x70];            // 0x4D4 layout unknown

    cRunnerAIPrivate(cRunnerAI* owner, cAIManager* manager, cScene* scene);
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
    void ResetRunnersOnBase();
    void RestoreRunnersFromRoster();
    void ResetRunnerOnBase(cPlayer* runner, bool slot);
    void RollStealDelays();
    void SetUnk4C4(cPlayer* runner, int value);
    void ClearUnk4C4();
    cPlayer* GetSelectedRunner();
    void Unk802649B4();
    void Unk80265A80();
    void RestoreRunnerToBase(cPlayer* runner);
    void NotifyPossiblePlayEnd();
    void NotifyPossiblePlayRestart();
    void StartPlay();
    void RemoveRunner(cPlayer* runner);
    void Unk8025E55C(cPlayer* runner);
    int GetUnk4C4(cPlayer* runner);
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
    bool HasRunnerPlayValue(cPlayer* runner);
    void AfterRunnerEventUpdate(cPlayer*);
    void SetFoulOrEndPlayPhase(int phase);
    void ResetActiveRunnerCommands();
    void CompleteLeadCommand(cPlayer* runner, int style);
    float GetStealSpeedTuning(cPlayer* runner);
};

#endif
