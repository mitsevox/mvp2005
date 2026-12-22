// fielderaiprivate.h: fielder selection and the defensive alignment records.
// EA's tuning records name the alignments and their registered members. The class names
// for the tuning records follow their type IDs. The header name is ours.
#ifndef FIELDERAIPRIVATE_H
#define FIELDERAIPRIVATE_H

#include <math.h>

#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/liveplayenum.h"
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/general/fieldpoints.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/defstrategymgr.h"

class cFielderAIPrivate;

// The six infielders in the order the records list them, which is their scorebook number less one.
// The names are ours.
enum {
    INFIELD_PITCHER,
    INFIELD_CATCHER,
    INFIELD_FIRSTBASE,
    INFIELD_SECONDBASE,
    INFIELD_THIRDBASE,
    INFIELD_SHORTSTOP,
    NUM_INFIELDERS
};

// The three outfielders, left to right. The names are ours.
enum {
    OUTFIELD_LEFT,
    OUTFIELD_CENTER,
    OUTFIELD_RIGHT,
    NUM_OUTFIELDERS
};

// Where each infielder stands for one alignment, filed under "isc": x and z in feet from home
// plate. y is not registered.
class cInfieldStrategyCoords : public cTunables {
public:
    COORD3 Coords[NUM_INFIELDERS];  // 0x4

    cInfieldStrategyCoords();
    virtual ~cInfieldStrategyCoords();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xDA07F2A0; }
    virtual cTunables* Create();

    static const char* ClassName() { return sClassName; }
    // The record registered under name.
    static cInfieldStrategyCoords* Find(const char* name);

    // Lists the six spots, under the tag "isc", one group per position.
    void RegisterCoords();
    // Where the fielder at position stands, in inches on the ground; the pitcher always stands on
    // the rubber.
    COORD3 GetCoords(int position);
    // position's slot in Coords; anything outside the infield reads the pitcher's.
    static int Index(int position);

    static const char* sClassName;
};

// An alignment's infield spots that replace the strategy's, filed under "ioc"; Valid says which
// positions this record moves.
class cInfieldOverrideCoords : public cTunables {
public:
    COORD3 Coords[NUM_INFIELDERS];  // 0x4
    bool Valid[NUM_INFIELDERS];     // 0x4C

    cInfieldOverrideCoords();
    virtual ~cInfieldOverrideCoords();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xEC1BCE8D; }
    virtual cTunables* Create();

    static const char* ClassName() { return sClassName; }
    // The record registered under name.
    static cInfieldOverrideCoords* Find(const char* name);

    // Lists the six spots and their Valid flags, under the tag "ioc".
    void RegisterCoords();
    // As cInfieldStrategyCoords::GetCoords.
    COORD3 GetCoords(int position);
    // As cInfieldStrategyCoords::Index.
    static int Index(int position);

    static const char* sClassName;
};

// One outfielder's spot in an outfield alignment, as registered ("LeftDepth%", "LeftAngleDeg").
// The member names are ours.
struct OutfieldSpot {
    float Depth;     // percent
    float AngleDeg;  // degrees
};

// One outfielder's spot as last worked out, in inches, and the scene and depth setting it was
// worked out for; not registered. The names are ours.
struct OutfieldSpotCache {
    COORD3 Coords;
    cScene* Scene;     // 0 until the first GetCoords
    int DepthSetting;  // 2 until the first GetCoords
};

// Where each outfielder stands for one alignment, filed under "osc": depth and angle.
class cOutfieldStrategyCoords : public cTunables {
public:
    OutfieldSpot Spots[NUM_OUTFIELDERS];        // 0x4
    OutfieldSpotCache mCache[NUM_OUTFIELDERS];  // 0x1C

    cOutfieldStrategyCoords();
    virtual ~cOutfieldStrategyCoords();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xEAB27FC1; }
    virtual cTunables* Create();
    // Clears each outfielder's cached spot, so the next GetCoords works it out again.
    virtual void Slot8();

    static const char* ClassName() { return sClassName; }
    // The record registered under name.
    static cOutfieldStrategyCoords* Find(const char* name);

    // Lists the three spots, under the tag "osc", one group per position.
    void RegisterCoords();
    // Where the outfielder at position stands, in inches on the ground, in scene's ballpark.
    // depthSetting 3 adds 10 to the record's depth percent and 4 takes 10 off. The spot is cached
    // per outfielder until the scene or the setting changes.
    COORD3 GetCoords(cScene* scene, int position, int depthSetting);
    // position's slot in Spots (the outfielders follow the infielders in the position numbers);
    // anything outside the outfield reads center field's.
    static int Index(int position);
    // spot as a point on the ground: spot.AngleDeg degrees off the x axis (a foul line), and
    // spot.Depth percent of the way from 150 feet out to 12 feet short of the fence along that line.
    COORD3 CalcCoords(cScene* scene, OutfieldSpot spot, int depthSetting);

    static const char* sClassName;
};

// The number of alignments each table below names. The names are ours.
enum {
    NUM_INFIELD_ALIGNMENTS = 17,
    NUM_INFIELD_OVERRIDES = 6,
    NUM_OUTFIELD_ALIGNMENTS = 14
};

// The records' names, one per alignment ("if_standard_rh", "ifo_guardlines_lh",
// "of_pullhitter_lh", ...). The tables are defined outside the fielder's code; the names are ours.
extern const char* gInfieldAlignmentNames[NUM_INFIELD_ALIGNMENTS];
extern const char* gInfieldOverrideNames[NUM_INFIELD_OVERRIDES];
extern const char* gOutfieldAlignmentNames[NUM_OUTFIELD_ALIGNMENTS];

// The point that stands for no spot, (-500, -500, -500) in inches. Defined outside the fielder's
// code; the name is ours.
extern const COORD3 gNoCoords;

// Where a fielder should stand. The name is ours. In progress: what mUnkC means is unknown.
struct FielderSpot {
    COORD3 Coords;  // gNoCoords when the position has no spot
    int mUnkC;      // 0, or the lookup mode when the spot is the one for job 3

    FielderSpot() : Coords(gNoCoords), mUnkC(0) {}
};

// Every alignment's records, looked up once by name, for the fielders of one scene. The class
// name is ours. In progress: GetJobSpot is not written yet.
class cDefensiveAlignments {
public:
    cScene* mScene;                                                // 0x0
    cInfieldStrategyCoords* mInfield[NUM_INFIELD_ALIGNMENTS];     // 0x4
    cInfieldOverrideCoords* mOverrides[NUM_INFIELD_OVERRIDES];    // 0x48
    cOutfieldStrategyCoords* mOutfield[NUM_OUTFIELD_ALIGNMENTS];  // 0x60

    cDefensiveAlignments(cScene* scene);
    virtual ~cDefensiveAlignments();

    // Where the fielder at position stands under the defense's current choices. mode 0 uses only
    // the alignments; 1 and 2 also read the infielder's job from cDefStrategyMgr::GetFielderJob.
    FielderSpot GetSpot(int position, int mode);
    // As above, for the given alignment indexes and outfield depth setting.
    FielderSpot GetSpot(int position, int infield, int override, int outfield, int depthSetting,
                        int mode);
    COORD3 GetBaseCoords(int base);
    COORD3 GetOffsetBaseCoords(int base, bool towardPrevious);
    COORD3 GetInsideBaseCoords(int base);
    // The fixed spot for an infielder whose job is 2, or a worked-out one for other jobs.
    COORD3 GetJobSpot(int position, int job);
    // The fixed spot that replaces the alignment's in mode 2 when UsesFixedSpot says so.
    COORD3 GetFixedSpot(int position, int job, int infield, int override);
    // Whether the infielder at position takes GetFixedSpot's spot: the first baseman (2) on job 3
    // unless the override is 4 or 5, and the third baseman (4) on a job other than 1 unless the
    // infield alignment is 9 or 12 to 14 or the override is 3 to 5.
    bool UsesFixedSpot(int position, int job, int infield, int override);
};

// The position and arrival time stored for one of the nine defensive slots.
// In progress: the purposes of the other reset fields remain open.
struct FielderPositionRecord {
    void Reset();

    int mUnk0;                    // 0x00 cleared when starting a prediction
    int mUnk4;                    // 0x04 cleared when starting a prediction
    COORD3 mUnk8;                 // 0x08 starts at the field origin
    float mUnk14;                 // 0x14 -1 when unset
    float mUnk18;                 // 0x18 -1 when unset
    int mUnk1C;                   // 0x1C -1 when unset
    COORD3 mPosition;             // 0x20 in inches on the field
    float mArrivalTime;           // 0x2C -1 until a prediction gives an arrival time
    float mUnk30;                 // 0x30 -1 when unset
    int mUnk34;                   // 0x34 -1 when unset
    COORD3 mUnk38;                // 0x38 starts at the field origin
    float mUnk44;                 // 0x44 -1 when unset
    int mUnk48;                   // 0x48 -1 when unset
    int mUnk4C;                   // 0x4C cleared when starting a prediction
    float mUnk50;                 // 0x50 cleared when starting a prediction
    float mUnk54;                 // 0x54 cleared when starting a prediction
    int mUnk58;                   // 0x58 starts in state 3
};

// Two indices and two flags consulted when reevaluating the fielder's assignments.
// In progress: the two assignments and flags have unresolved roles.
struct FielderAssignmentState {
    void Reset();

    int mUnk0;                    // 0x00 -1 when unassigned
    int mUnk4;                    // 0x04 -1 when unassigned
    int mFlag;                    // 0x08 cleared on reset
    int mOtherFlag;               // 0x0C cleared on reset
};

// Part of the live-play runner selection state. In progress: the saved slots and current runner
// records are modeled. The retail vtable at +0x364 is reserved by cLivePlayAI.
// The original type name and full extent are unknown.
struct FielderRunnerSelection {
    SavedRunnerRecord* GetSavedRunner(int slot) {
        if (slot < 9 || slot > 12)
            return 0;
        return &mSavedRunners[slot - 9];
    }

    BaseTaskRecord2C* GetRunner(int slot) {
        if (slot < 9 || slot > 12)
            return 0;
        return &mRunners[slot - 9];
    }

    char mPad0[0x1AC];           // 0x000 other selection state is unmodeled
    SavedRunnerRecord mSavedRunners[4]; // 0x1AC saved entries for field slots 9 through 12
    char mPad2AC[0x2B4 - 0x2AC]; // 0x2AC intervening slot record is unmodeled here
    BaseTaskRecord2C mRunners[4]; // 0x2B4 records for field slots 9 through 12
};

// One entry on a fielder's live-play task list. In progress: most of the payload is unmodeled.
struct FielderTask {
    ~FielderTask() {}

    // Restores the options the AI starts from when it considers the task again.
    void ResetOptions()
    {
        mUnkA4 = 1;
        mUnk80 = 0.0f;
        mUnk9C = 0;
        mUnkAC = 0;
    }
    bool HasPriorityAssignment();
    bool UsesCatchAnimation();
    bool HasBallTarget();
    bool IsSkippedInBallTaskSearch();

    int mCode;                    // 0x00 code used to dispatch the task
    char mPad4[0x1C - 0x04];      // 0x04..0x1B unmodeled task payload
    int mTargetBase;              // 0x1C base used when rebuilding the assignment
    char mPad20[0x28 - 0x20];     // 0x20..0x27 unmodeled task payload
    cPlayer* mTargetPlayer;       // 0x28 player whose defensive slot supplies the target
    char mPad2C[0x80 - 0x2C];     // 0x2C..0x7F unmodeled task payload
    float mUnk80;                 // 0x80 cleared when resetting the first task's options
    char mPad84[0x90 - 0x84];    // 0x84..0x8F unmodeled task payload
    float mRemainingTime;        // 0x90 seconds before the assignment is rebuilt
    char mPad94[0x9C - 0x94];    // 0x94..0x9B unmodeled task payload
    int mUnk9C;                   // 0x9C cleared when resetting the first task's options
    char mPadA0[0xA4 - 0xA0];    // 0xA0..0xA3 unmodeled task payload
    int mUnkA4;                   // 0xA4 set to 1 when resetting the first task's options
    int mUseSelectedCatchPoint;   // 0xA8 1 selects the shared catch point
    int mUnkAC;                   // 0xAC cleared when resetting the first task's options
    char mPadB0[0xD8 - 0xB0];    // 0xB0..0xD7 unmodeled task payload
};

// One fielder's current tasks. The live-play AI walks the active prefix.
struct FielderTaskRecord {
    // Ends every task on the list.
    void Clear()
    {
        for (int i = 0; i < mTaskCount; i++)
            mTasks[i].~FielderTask();
        mTaskCount = 0;
    }

    int mTaskCount;                // 0x00 number of active task records
    FielderTask mTasks[6];         // 0x04 active and unused task entries
};

// One of the options the live-play AI weighs when it gives out assignments. In progress: only the
// size and the vtable are known.
struct AssignmentOption {
    virtual ~AssignmentOption() {}

    char mPad0[0x14];              // 0x00 layout unknown
};

// The options for the current play, the first mCount of them in use. The name is ours.
struct AssignmentOptionList {
    void Clear()
    {
        for (int i = 0; i < mCount; i++)
            mOptions[i].AssignmentOption::~AssignmentOption();
        mCount = 0;
    }

    int mCount;                    // 0x00
    AssignmentOption mOptions[9];  // 0x04
};

// The play chosen at a base. The name is ours.
struct LivePlayAction {
    void Reset()
    {
        mBase = -1;
        mTable = 0;
        mUnk8 = 0;
    }

    int mBase;                     // 0x0 -1 when no base has been selected
    int mTable;                    // 0x4 chooses the action table for mode 3
    int mUnk8;                     // 0x8 role unknown
};

// Where and when each fielder can reach the live ball, and how the fielders compare. The name is
// ours. In progress: the members no reconstructed code tells apart keep their offsets.
struct LivePlayPredictions {
    void Reset();

    int mUnk0;                     // 0x000 cleared on reset
    int mUnk4;                     // 0x004 set once a fielder's position says so
    int mUnk8;                     // 0x008 cleared on reset
    float mUnkC;                   // 0x00C -1 on reset
    FielderPositionRecord mPositions[9];    // 0x010 indexed by defensive slot
    FielderAssignmentState mAssignments[9]; // 0x34C indexed by defensive slot
    LivePlayRank mUnk3DC[9];       // 0x3DC
    LivePlayRank mUnk448[9];       // 0x448 fielders sorted by time and distance
    LivePlayRank mUnk4B4[9];       // 0x4B4
    COORD3 mUnk520;                // 0x520
    COORD3 mUnk52C;                // 0x52C
    char mPad538[0xC];             // 0x538 role unknown
    COORD3 mUnk544;                // 0x544
    COORD3 mUnk550;                // 0x550
    COORD3 mUnk55C;                // 0x55C
    COORD3 mUnk568;                // 0x568
    char mPad574[0xC];             // 0x574 role unknown
    COORD3 mUnk580;                // 0x580
    COORD3 mUnk58C;                // 0x58C
    COORD3 mUnk598;                // 0x598
    COORD3 mUnk5A4;                // 0x5A4
    float mUnk5B0;                 // 0x5B0 -1 on reset
    float mUnk5B4;                 // 0x5B4 0 on reset
    float mUnk5B8;                 // 0x5B8 -1 on reset
    float mUnk5BC;                 // 0x5BC -1 on reset
    char mPad5C0[4];               // 0x5C0 role unknown
    float mUnk5C4;                 // 0x5C4 -1 on reset
    float mUnk5C8;                 // 0x5C8 -1 on reset
    char mPad5CC[4];               // 0x5CC role unknown
    float mBallEventTime;          // 0x5D0 scene time for a predicted ball event, or -1
    float mUnk5D4;                 // 0x5D4 -1 on reset
    float mUnk5D8;                 // 0x5D8 -1 on reset
    float mUnk5DC;                 // 0x5DC -1 on reset
    LivePlayAction mAction;        // 0x5E0
};

// Position tests used by live play when choosing defenders and covering bases.
// In progress: the data behind the receiver is unmodeled.
class FielderSlotRules {
public:
    int IsOutfieldSlot(int slot);
    bool IsOutsideOutfield(int slot);
    bool IsInfieldCoverageSlot(int base, int slot);
    bool IsInInfield(const COORD3& point);
};

// Live-play state accessed by the private fielder AI. The name follows EA's liveplayai.cpp path.
// In progress: the scene, selected tracking fields and their flag readers are modeled.
class cLivePlayAI {
public:
    void SetFielderAI(cFielderAIPrivate* ai);
    void SelectTaskFielder(int slot);
    cPlayer* GetDefender(int slot) const { return mDefenders[slot]; }
    void SetDefender(int slot, cPlayer* player) { *(mDefenders + slot) = player; }
    int GetTaskCount(int slot) const { return mTasks[slot].mTaskCount; }
    FielderTaskRecord* GetTasks(int slot) { return &mTasks[slot]; }
    void LoadDefensiveRoster();
    void ResetDefensiveRoster();
    // Ends every fielder's tasks.
    void ClearTasks()
    {
        for (int slot = 0; slot < 9; slot++)
            mTasks[slot].Clear();
    }
    int GetOutCount();
    bool IsUserFielding();
    void Unk80205684();
    bool IsSceneOptionMode1();
    bool IsSceneOptionMode2();
    bool IsBallHeldOrCatchImminent();
    bool HasTimeBeforeBallEvent(float window);

    cScene* mScene;               // 0x000 scene used by the live-play checks
    cBallActor* mBall;            // 0x004 tracked live ball
    cPlayer* mDefenders[9];       // 0x008 defensive lineup players by slot
    char mPad2C[0x30 - 0x2C];     // 0x02C layout before the state code is unknown
    int mUnk30;                   // 0x030 live-play state code
    int mUnk34;                   // 0x034 the way the live play started, 0 to 4
    int mAssignmentOptionsActive; // 0x038 set while assignment options are active
    char mPad3C[4];              // 0x03C unresolved live-play state
    int mUnk40;                   // 0x040 cleared when the ball holder takes the primary assignment
    int mUnk44;                   // 0x044 flag checked alongside the live-play state
    int mUnk48;                   // 0x048 set by assignment option bit 0
    int mUnk4C;                   // 0x04C set by assignment option bit 2
    int mUnk50;                   // 0x050 set by assignment option bit 3
    int mUnk54;                   // 0x054 first flag in the paired state check
    int mUnk58;                   // 0x058 set by assignment option bit 5
    int mUnk5C;                   // 0x05C second flag in the paired state check
    int mUnk60;                   // 0x060 also set by assignment option bit 2
    char mPad64[0x70 - 0x64];     // 0x064 unresolved live-play state
    int mUnk70;                   // 0x070 a steal does not move the fielders while it is set
    char mPad74[0x80 - 0x74];     // 0x074 unresolved live-play state
    int mUnk80;                   // 0x080 cleared when the ball holder takes the primary assignment
    char mPad84[0xA4 - 0x84];     // 0x084..0x0A3 layout before the selected fielder is unresolved
    int mSelectedFielderSlot;     // 0x0A4 -1 when none is selected
    float mUnkA8;                 // 0x0A8 selected fielder time read by a catch goal
    char mPadAC[0xC0 - 0xAC];     // 0x0AC prediction position and unresolved surrounding state
    BaseFielderAssignments mBaseAssignmentsC0; // 0x0C0 four-word prefix indexed by base
    char mPadD0[0xD4 - 0xD0];    // 0x0D0 retail vtable slot completing the first assignment record
    BaseFielderAssignments mBaseAssignmentsD4; // 0x0D4 four-word prefix cleared on reassignment
    char mPadE4[0x19C - 0xE4];    // 0x0E4 second record's retail vtable slot, then unknown state
    int mUnk19C;                  // 0x19C cleared when task 15 gives out new assignments
    char mPad1A0[0x1B8 - 0x1A0];  // 0x1A0 unresolved live-play state
    int mTrackedFielderSlot;      // 0x1B8 -1 when unassigned
    int mAlternateFielderSlot;    // 0x1BC -1 when unassigned
    int mUnk1C0;                  // 0x1C0 word recorded with the alternate slot
    int mUnk1C4;                  // 0x1C4 value returned for the tracked slot
    char mPad1C8[4];              // 0x1C8..0x1CB role of the word before the third slot is unknown
    int mUnk1CC;                  // 0x1CC separate assignment slot, -1 when unassigned
    int mUnk1D0;                  // 0x1D0 word recorded with the third slot
    char mPad1D4[4];              // 0x1D4 unresolved live-play state
    AssignmentOptionList mOptions; // 0x1D8 the options for the current play
    FielderRunnerSelection mRunnerSelection; // 0x2B4 runner selection through the four records
    char mPad618[0x6A8 - 0x618];  // 0x618 runner subsection's retail vtable, then unknown state
    LivePlayPredictions mPredictions; // 0x6A8 who can reach the ball, and when
    char mPadC94[0xCA4 - 0xC94];  // 0xC94 state before the task records is unmodeled
    int mUnkCA4;                  // 0xCA4 cleared on reset
    FielderTaskRecord mTasks[9];   // 0xCA8 indexed by defensive slot
    int mTaskFielderSlot;         // 0x3A5C the currently selected slot, -1 when reset
    FielderTaskRecord* mTaskFielder;  // 0x3A60 selected record, 0 when reset
    cFielderAIPrivate* mFielderAI; // 0x3A64 used for defensive positions and assignment lists
    int mUnk3A68;                // 0x3A68 cleared with a roster change
    int mUnk3A6C;                // 0x3A6C cleared with a roster change
};

// Fielding state reset before pitching and after a lead command. In progress: the two reset
// floats and the word paired with them have unresolved roles.
struct FieldingState {
    void Reset()
    {
        mUnk8 = 0;
        mSlot = -1;
        mUnk10 = 0.0f;
        mUnk14 = 0.0f;
    }
    bool HasCoverageOverrideTimeElapsed();
    bool HasBaseCoverageTimeElapsed();

    cFielderAIPrivate* mOwner;   // 0x00 assigned by the fielding AI constructor
    int mUnk4;                    // 0x04 cleared before the windup
    int mUnk8;                    // 0x08 cleared when the slot is inactive
    int mSlot;                    // 0x0C -1 for an inactive state
    float mUnk10;                // 0x10 zeroed when the slot is inactive
    float mUnk14;                // 0x14 zeroed when the slot is inactive
};

// In progress: defending-side control history. The names are inferred from the input checks.
struct cFielderAIUnkC4 {
    cFielderAIUnkC4(cScene* scene);
    void Reset(cScene* scene);
    void ClearReleasedBaseControl();

    cScene* mScene;              // 0x00 the scene that owns the defensive controller
    int mUnk4;                   // 0x04 word cleared on reset
    float mUnk8;                 // 0x08 control calculation result
    float mUnkC;                 // 0x0C decreased with elapsed frames for the controlled fielder
    float mUnk10;                // 0x10 float cleared on reset
    float mUnk14;                // 0x14 fallback used in the control calculation
    float mUnk18;                // 0x18 accumulated input
    int mLastBaseControl;        // 0x1C last base control index, -1 when released
    cPlayer* mControlledFielder; // 0x20 compared against the defending lineup
};

// The last two fielders who had the ball. The name is ours.
struct RecentFielders {
    void Reset()
    {
        mSlot = -1;
        mPreviousSlot = -1;
    }
    void Record(int slot)
    {
        if (slot != mSlot) {
            mPreviousSlot = mSlot;
            mSlot = slot;
        }
    }

    int mSlot;          // 0x00 -1 until a player is recorded
    int mPreviousSlot;  // 0x04 -1 until a second player is recorded
};

// Which fielders have settled into the ready stance for the pitch. The names are ours.
struct FielderReadyStances {
    void Reset();
    void SetReady(int slot, int ready) { *(mReady + slot) = ready; }
    int RollReady(int slot, int betweenPitches);

    cFielderAIPrivate* mOwner;  // 0x00 assigned by the fielding AI constructor
    float mFrames;               // 0x04 frames spent waiting, counted once per fielder
    int mReady[9];               // 0x08 by defensive slot; picks the standing pose
};

// The assignment options prefix used by the private fielder AI.
struct FieldingAssignmentOptions {
    void EnableOptions(int mask);
    void Disable();
    void Begin();

    cLivePlayAI* mLivePlay;  // 0x00 shared live-play state
    float mScheduledTime;  // 0x04 time updated when the option list is built
};

// Works out where and when each fielder meets the live ball. The name is ours.
struct FieldingPredictor {
    void ResetPositions();

    cLivePlayAI* mLivePlay;  // 0x00 shared live-play state
};

// What one fielder is to do next, turned into animation actions by CreateFielderAction. The name
// is ours. In progress: the members no reconstructed code tells apart keep their offsets.
struct cFielderCommand {
    cFielderCommand() { Reset(); }
    void Reset();

    void SetDirection(const COORD3& direction)
    {
        mDirection = direction;
        SetHasDirection(1);
    }
    void SetHasDirection(int hasDirection) { mHasDirection = hasDirection; }

    COORD3 GetDestination() { return mDestination; }
    COORD3 GetCatchPoint() { return mCatchPoint; }
    COORD3 GetVelocity() { return mVelocity; }
    COORD3 GetUnk4C() { return mUnk4C; }
    COORD3 GetUnk58() { return mUnk58; }
    COORD3 GetDirection() { return mDirection; }
    int GetUnk24() { return mUnk24; }
    int GetUnk88() { return mUnk88; }

    cPlayerAction* mAction;  // 0x00 actions already built for the command, or 0
    int mCode;               // 0x04 index into the action creators
    int mUnk08;              // 0x08 passed to the actions' mUnk34
    int mUnk0C;              // 0x0C passed to the actions' mUnk38
    int mBase;               // 0x10 the base the fielder goes to, or -1
    union {
        cPlayer* mTargetPlayer; // 0x14 the other player in the command
        int mPickupMode;        // 0x14 passed to a pickup goal by code 45
    };
    int mUnk18;              // 0x18 passed to the actions' mUnk40
    int mAnimation;          // 0x1C the throw's animation selector
    int mMoveMode;           // 0x20 a cMoveGoal mode, or 0
    int mUnk24;              // 0x24 the kind of play at the base
    COORD3 mDestination;     // 0x28 where the fielder goes
    COORD3 mCatchPoint;      // 0x34 where the ball is caught or thrown
    COORD3 mVelocity;        // 0x40 the velocity carried into a catch
    COORD3 mUnk4C;           // 0x4C first point given to the catch goal
    COORD3 mUnk58;           // 0x58 second point given to the catch goal
    COORD3 mDirection;       // 0x64 the way the fielder faces, if mHasDirection
    float mTime;             // 0x70 scene time in seconds of the catch
    float mArrivalTime;      // 0x74 scene time in seconds to arrive by, or -1
    float mRunSpeed;         // 0x78 speed scale of a controlled fielder
    int mHasDirection;       // 0x7C mDirection is set
    int mUnk80;              // 0x80 role unknown
    int mUnk84;              // 0x84 passed to a pickup goal's flag 23
    int mUnk88;              // 0x88 role unknown
    int mUnk8C;              // 0x8C passed to a catch goal's flag 16
    int mUnk90;              // 0x90 passed to a catch goal's flag 15
    int mUnk94;              // 0x94 passed to the catch goal
    int mUnk98;              // 0x98 role unknown
    int mUnk9C;              // 0x9C passed to a base play
    int mUnkA0;              // 0xA0 passed to a base play
    int mUnkA4;              // 0xA4 passed to a base play
    int mUnkA8;              // 0xA8 role unknown
};

// Puts every value back to that of a command with nothing to do.
inline void cFielderCommand::Reset()
{
    mCode = 0;
    mUnk08 = 2;
    mUnk0C = 2;
    mAnimation = 0;
    mMoveMode = 0;
    mBase = -1;
    mDestination = gZeroCoord3;
    mUnk18 = 5;
    mTargetPlayer = 0;
    mAction = 0;
    mTime = 0.0f;
    mCatchPoint = gZeroCoord3;
    mVelocity = gZeroCoord3;
    mDirection = gZeroCoord3;
    mUnk4C = gZeroCoord3;
    mUnk58 = gZeroCoord3;
    mHasDirection = 0;
    mArrivalTime = -1.0f;
    mRunSpeed = 0.0f;
    mUnk9C = 17;
    mUnkA0 = -1;
    mUnk80 = 0;
    mUnk84 = 0;
    mUnk88 = 0;
    mUnk24 = 0;
    mUnk8C = 0;
    mUnk90 = 0;
    mUnk94 = 0;
    mUnk98 = 0;
    mUnkA4 = 0;
    mUnkA8 = 0;
}

// Builds the actions for a command, from the table of creators by command code.
cPlayerAction* CreateFielderAction(cScene* scene, cPlayer* fielder, cFielderCommand* command);

// Whether the player catches the ball within a frame.
bool IsCatchDue(cPlayer* player);

// The nine fielders' commands. The name is ours.
struct cFielderCommandSet {
    cFielderCommandSet& operator=(const cFielderCommandSet& other)
    {
        if (this != &other)
            MEM_copy(this, &other, sizeof(*this));
        return *this;
    }

    cFielderCommand* Get(int slot) { return &mCommands[slot]; }

    cFielderCommand mCommands[9];  // by defensive slot
};

// The fielder AI's private state. The name follows EA's source path and the offsets come from the
// selection methods. In progress: the alignment base, parts of the live-play state and the
// fielder selection lists are known.
class cFielderAIPrivate : public cDefensiveAlignments, public FielderPlaySelection {
public:
    void Reset();
    void ResetForPlay();
    void PreparePitch();
    void Unk801DD98C(int);
    void Unk801DDADC(cPlayer* player, bool refresh, int option);
    void RefreshDefaultDefensiveAssignments();
    void ResetCatcherWatchForLivePlay();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void ClearPlay();
    void Unk801DDF04();
    void Unk801DE028();
    bool AreFieldersInPlace();
    bool IsRunnerPlayAtBase(cPlayer* fielder, int base);
    void ChooseCommands();
    void PerformCommand(cFielderCommand* command, cPlayer* fielder);
    void PerformCommands();
    // Replaces the commands the fielders act on.
    void SetCommands(const cFielderCommandSet& commands) { mCommands = commands; }
    void ResetCommands(cFielderCommandSet* commands);
    void SendFieldersToDugout();
    void ChooseDugoutCommands(cFielderCommandSet* commands);
    void ChooseBetweenPitchCommands(cFielderCommandSet* commands, int beforePitch);
    void ChoosePitchReadyCommands(cFielderCommandSet* commands);
    void ChooseWindupCommands(cFielderCommandSet* commands);
    void ChoosePitchCommands(cFielderCommandSet* commands);
    void ChooseLivePlayCommands(cFielderCommandSet* commands);
    void ChooseDeadBallCommands(cFielderCommandSet* commands);
    void ChooseMode4Commands(cFielderCommandSet* commands);
    void MoveToSpot(cFielderCommand* command, cPlayer* fielder, int spotMode);
    void RunToDugout(cFielderCommand* command, cPlayer* fielder);
    int WaitForPitch(cFielderCommand* command, cPlayer* fielder);
    void WaitForRelease(cFielderCommand* command, cPlayer* fielder);
    void HoldReadyStance(cFielderCommand* command, cPlayer* fielder);
    int FaceHome(cFielderCommand* command, cPlayer* fielder);
    int ReturnToSpot(cFielderCommand* command, cPlayer* fielder);
    int GetSpotState(cPlayer* fielder, const COORD3& spot);
    bool IsNearSpot(cPlayer* fielder, const COORD3& spot);
    COORD3 GetFacing(cPlayer* fielder, const COORD3& point, int target);
    void RumbleForCatch(int controller, float speed);
    void ResetFielderPickups();
    void RestoreRecentFielderFlag();
    float GetCachedFieldingDistance();
    bool PassesMode7Check();
    bool PassesFieldingDistanceCheck();
    float CalculateFieldingDistance();
    bool PassesRunnerLivePlayCheck();
    void ResetForRosterChange();
    void ResetAssignments();
    void UpdateRunnerChecksForTransition();
    void UpdateRunnerChecks();
    void SetRunnerEvent(cPlayer* runner, int mode);
    void ResetAssignmentOptions();
    void CoverCenterFieldSingleBasesEmpty();
    void CoverCenterFieldSingleFirst();
    void CoverCenterFieldSingleFirstAndThird();
    void CoverCenterFieldSingleSecondOrLoaded();
    void CoverRightFieldSingleBasesEmpty();
    void CoverRightFieldSingleFirst();
    void CoverRightFieldSingleSecondOrLoaded();
    void CoverRightFieldSingleThird();
    void CoverRightFieldSingleBasesLoaded();
    void CoverLeftFieldDoubleBasesEmpty();
    void CoverLeftFieldDoubleFirst();
    void CoverLeftFieldDoubleSecond();
    void CoverLeftFieldDoubleThird();
    void CoverLeftFieldDoubleSecondAndThird();
    void CoverLeftFieldDoubleWithRunners();
    void CoverLeftFieldLineDoubleBasesEmpty();
    void CoverRightFieldFoulDouble();
    void CoverLeftFieldFlyDoubleBasesEmpty();
    void CoverLeftFieldFlyDoubleFirst();
    void CoverLeftFieldFlyDoubleSecond();
    void CoverLeftFieldFlyDoubleThird();
    void CoverLeftFieldFlyDoubleSecondAndThird();
    void CoverRightFieldFlyDoubleBasesEmpty();
    void CoverRightFieldFlyDoubleFirst();
    void CoverRightFieldFlyDoubleSecond();
    void CoverRightFieldFlyDoubleThird();
    void CoverRightFieldFlyDoubleFirstAndThird();
    void CoverRightFieldFlyDoubleSecondAndThird();
    void CoverLeftFieldPopFly();
    void CoverLeftFieldPopFlyThird();
    void CoverCenterFieldPopFly();
    void CoverCenterFieldPopFlyAlternate();
    void CoverRightFieldPopFly();
    void CoverRightFieldPopFlyThird();
    void CoverOverWallLeft();
    void CoverOverWallRight();
    void DefaultPlayCoverage();
    void StandardPitchCoverage();
    void CoverLeftFieldSingleBasesEmpty();
    void CoverLeftFieldSingleFirst();
    void CoverLeftFieldSingleSecondOrLoaded();
    void CoverLeftFieldSingleSecondAndThird();
    void CoverLeftFieldLineDoubleWithRunners();
    void CoverLeftFieldFoulDouble();
    void CoverRightFieldDoubleBasesEmpty();
    void CoverRightFieldDoubleWithRunners();
    void CoverRightFieldLineDoubleBasesEmpty();
    void CoverRightFieldLineDoubleWithRunners();
    void WildPitchCoverage();
    void DroppedStrikeAtCatcherCoverage();
    void LooseDroppedStrikeCoverage();
    void SacrificeBuntFirstCoverage();
    void SacrificeBuntSecondPlayFirstCoverage();
    void SacrificeBuntSecondPlayThirdCoverage();
    void SacrificeBuntThirdCoverage();
    void CoverHomeStealFromCatcher();
    void CoverSecondStealFromCatcher();
    void CoverThirdStealFromCatcher();
    void CoverSecondStealFromPitcher();
    void CoverThirdStealFromPitcher();
    void CoverHomeStealFromPitcher();
    void CoverFirstBasePickoff();
    void CoverSecondBasePickoff();
    void CoverThirdBasePickoff();
    void CoverLeftFieldFoulSingle();
    void CoverRightFieldFoulSingle();
    void CoverRightFieldSingleFirstAndThird();
    void CoverLeftFieldPopFlyBasesEmpty();
    void CoverRightFieldPopFlyBasesEmpty();
    void RefreshFielderAssignments(int slot, int option);
    bool CheckMode7LivePlayState();
    bool IsLivePlayControl196Active();
    bool IsFieldingControl197Active();
    bool Unk801E914C();
    bool IsFieldingControl199Active();
    bool IsFieldingControl189Active();
    bool IsFieldingControl190Active();
    bool IsTaskCategory17Through22(int category);
    bool ClearFielderBaseAssignment(int slot);
    bool ClearBothBaseAssignments(int slot);
    void GetFielderPrediction(int slot, COORD3* position, float* time);
    bool FirstTaskUsesSelectedCatchPoint(int slot);
    cPlayer* GetBallHolderOrThrowTarget(cBallActor* ball);
    float EstimateBallControlTime(COORD3* position);
    float EstimateFielderArrivalTime(cPlayer* player, const COORD3* point, int mode);
    float EstimateFielderTravelTime(cPlayer* fielder);
    bool GetLiveBallCatchPoint(COORD3* position);
    bool HasTimelyFielderPrediction(int slot);
    bool PassesControlledFielderCheck();
    void UpdateRunnerWatchForBallState(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchNearBase(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchForAction(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchForFlight(cPlayer* fielder, cBallActor* ball);
    void Unk801EA03C(cPlayer* runner, cPlayer* fielder, int reason);
    bool Unk801EA458();

    int GetPrimaryFielderSlot(int index);
    int GetSecondaryFielderSlot(int index);
    bool HasPrimaryFielderSlot(int slot);
    void AddPrimaryFielderSlot(int slot);
    void AddSecondaryFielderSlot(int slot);
    bool HasActivePrimaryFielderSlot(int slot);
    bool HasActiveSecondaryFielderSlot(int slot);
    void EnterLivePlayState6(int, FielderTaskRecord*);
    bool HasSecondaryFielderSlot(int slot);
    void ClearPrimaryFielderSlots();
    void ClearSecondaryFielderSlots();
    int GetSelectedFielderSlot();
    bool HasFieldingDisplayTimeExpired();
    float GetElapsedFieldingTime();

    void ClearUnk120();
    void EnterMode7();
    void EnterMode5();
    void EnterMode7Unless8();
    void EnterMode8(int);
    void EnterMode8IfRequested(int first, int second);
    void Unk801DDDF8();
    void Unk801DDE04();
    void BeginMode4();
    void SetControlInput(float value);
    float GetControlInput();
    void ClearRecentFielderSlots();
    void SetUnkBC();

    int GetTrackedFielderValue(int slot);
    int GetTrackedFielderSlot();
    int GetAlternateFielderSlot();
    void SetTrackedFielderSlot(int slot);
    void SetAlternateFielderSlot(int slot);
    void ClearTrackedFielderSlot(int slot);
    void ClearAlternateFielderSlot(int slot);
    int GetAdditionalFielderSlot();
    void SetAdditionalFielderSlot(int slot);
    void ClearAdditionalFielderSlot(int slot);
    void SetAdditionalFielderValue(int value);
    bool HasBothLivePlayFlags();
    void SetTrackedFielderValue(int value);
    void SetAlternateFielderValue(int value);
    void Unk801F5E18();
    void Unk801F5EF0();
    void Unk801F683C(cPlayer* player);
    void Unk801F67E0();

private:
    void UpdateFielders();
    void ChooseGameCannonCommands();
    int ReadFieldingDirection(COORD3* direction);
    void Unk801EA36C(cBallActor* ball, cPlayer* fielder);
    bool StartLivePlay();
    bool RestartLivePlay();
    void PredictBattedBall();
    void StartLivePlay3();
    void StartLivePlay2();
    void StartLivePlay4();
    void PredictBallInPlay();
    void AssignBaseCovers(int option);
    bool IsOneFielderBusyAtMost();
    void Unk801F1CA0();
    void Unk801F7EA4();
    void NotifyRunnerWatches(int reason);
    bool IsHardHitBall(int unused, COORD3 velocity);
    float GetBallDistanceFromHome();
    bool IsAnyFielderInCode20To27();
    void ResetFirstTaskOptions();
    void AssignSelectedFielderToBase(int base);
    void AssignSelectedFielderToCoverBase(int base);
    void QueueBaseCoverTask(int base, int recordAssignment);
    void AssignSelectedFielderWithCoverageFallback(int base);
    void AssignSelectedFielderWithSecondaryCoverageFallback(int base);
    void QueueAlternateBaseTask(int base, int taskMode, int taskOption);
    void AssignSelectedFielderToSecondaryBase(int base);
    void AssignSelectedFielderToFirstBase(int value);
    void EvaluateAdditionalFielderTask(int value);
    void QueueOutfieldBackup(int taskMode, int taskOption);
    void QueueLeftFieldBackup(int taskMode, int taskOption);
    void QueueRightFieldBackup(int taskMode, int taskOption);
    bool UsesWideFieldingRange(cPlayer* player);
    void ChooseCloseFieldingTask(cPlayer* player, const COORD3* target, int* taskCode);
    void RebuildBaseTaskWithTargetPlayer(int slot, FielderTaskRecord* record);
    void UpdateTask7(int slot, FielderTaskRecord* record);
    void UpdateTimedFielderTask(int slot, FielderTaskRecord* record);
    void ResetTaskOptionsForOtherHolder(int slot, FielderTaskRecord* record);
    bool QueuePitcherAlternateHomeTask();
    void UpdateWhenBallHolderNotPrimary();
    bool AssignBallHolderAsPrimary();
    void ResetTaskOptionsAndRefreshAssignments(int slot, FielderTaskRecord* record);
    void UpdateTask45(int slot, FielderTaskRecord* record);
    void UpdateTask5(int slot, FielderTaskRecord* record);
    void UpdateTask15(int slot, FielderTaskRecord* record);
    void UpdateTask21(int slot, FielderTaskRecord* record);
    void UpdateTask31(int slot, FielderTaskRecord* record);
    void UpdateTask39(int slot, FielderTaskRecord* record);

    friend class cFielderAI;
    friend struct FieldingState;
    friend struct FielderReadyStances;

    // The scene constructor stays private while the remaining virtual bases are unresolved.
    cFielderAIPrivate(cScene* scene);

    FieldingAssignmentOptions mAssignmentOptions; // 0x0A0 live-play assignment options
    FieldingPredictor mPredictor; // 0x0A8 works out who can reach the ball
    RecentFielders mRecentFielders; // 0x0AC the last two fielders on the ball
    char mPadB4[4];               // 0x0B4 unresolved live-play state
    int mUnkB8;                   // 0x0B8 cleared when processing the ball holder
    int mUnkBC;                   // 0x0BC flag with an unknown purpose
    int mUnkC0;                   // 0x0C0 state code that gates the selected fielder
    cFielderAIUnkC4 mBaseControls; // 0x0C4 defending-side control history
    float mUnkE8;                 // 0x0E8 reset to -1.0 during reassignment
    char mPadEC[0xF8 - 0xEC];     // 0x0EC unresolved live-play state
    float mElapsedFieldingTime;      // 0x0F8 time accumulated during fielding
    char mPadFC[0x11C - 0xFC];    // 0x0FC unresolved live-play state
    FieldingState mFieldingState; // 0x11C paired with the runner's lead command
    FielderReadyStances mReadyStances; // 0x134 who stands ready for the pitch
    float mControlInput;          // 0x160 last reading from the fielding controller
    char mPad164[4];             // 0x164 unresolved live-play state
    int mMode;                    // 0x168 controls the mode dispatch
    cFielderCommandSet mCommands; // 0x16C the commands last given to the fielders
    float mMode4Countdown;        // 0x778 time remaining in mode 4
    COORD3 mPitchCatchPoint;      // 0x77C where the pitch reaches the catcher, in inches
    int mPitchPending;            // 0x788 set at the release until the catcher has reacted
    int mUnk78C;                  // 0x78C fielder state code consulted by the AI manager
    float mPitchCatchTime;        // 0x790 scene time in seconds of the catch, or -99
    int mSecondaryFielderCount;    // 0x794
    int mPrimaryFielderCount;      // 0x798
    int mSecondaryFielderSlots[3]; // 0x79C
    int mPrimaryFielderSlots[3];   // 0x7A8
    int mFieldingDistanceCached;  // 0x7B4 zero until the distance has been computed
    float mFieldingDistance;      // 0x7B8 negative when the cached distance is unavailable
};

inline void cFielderAI::ForgetRecentFielders()
{
    mPrivate->mRecentFielders.Reset();
}

#endif
