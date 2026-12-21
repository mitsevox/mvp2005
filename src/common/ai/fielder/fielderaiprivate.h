// fielderaiprivate.h: fielder selection and the defensive alignment records.
// EA's tuning records name the alignments and their registered members. The class names
// for the tuning records follow their type IDs. The header name is ours.
#ifndef FIELDERAIPRIVATE_H
#define FIELDERAIPRIVATE_H

#include <math.h>

#include "common/ai/fielder/liveplaytasks.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/defstrategymgr.h"

class cFielderAIPrivate;

// The front of the pitcher's rubber in inches, 60.5 feet from home plate along the diagonal x = z.
// The name is ours.
static const COORD3 kPitchersRubber = { 513.3595f, 0.0f, 513.3595f };
// The middle of each base bag, in inches. Bases start with first at 0.
static const COORD3 kBaseCenters[] = {
    {    7.5f, 0.0f, 1072.5f },
    { 1080.0f, 0.0f, 1080.0f },
    { 1072.5f, 0.0f,    7.5f },
    {    7.5f, 0.0f,    7.5f }
};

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
    int mTaskCount;                // 0x00 number of active task records
    FielderTask mTasks[6];         // 0x04 active and unused task entries
};

// Position tests used by live play when choosing defenders and covering bases.
// In progress: the data behind the receiver is unmodeled.
class FielderSlotRules {
public:
    int IsOutfieldSlot(int slot);
    bool IsOutsideOutfield(int slot);
    bool IsInfieldCoverageSlot(int base, int slot);
};

// Live-play state accessed by the private fielder AI. The name follows EA's liveplayai.cpp path.
// In progress: the scene, selected tracking fields and their flag readers are modeled.
class cLivePlayAI {
public:
    void SetFielderAI(cFielderAIPrivate* ai);
    void SelectTaskFielder(int slot);
    void ResetDefensiveRoster();
    int GetOutCount();
    bool Unk802055F4();
    bool IsSceneOptionMode1();
    bool IsSceneOptionMode2();
    bool IsBallHeldOrCatchImminent();
    bool HasTimeBeforeBallEvent(float window);

    cScene* mScene;               // 0x000 scene used by the live-play checks
    cBallActor* mBall;            // 0x004 tracked live ball
    cPlayer* mDefenders[9];       // 0x008 defensive lineup players by slot
    char mPad2C[0x30 - 0x2C];     // 0x02C layout before the state code is unknown
    int mUnk30;                   // 0x030 live-play state code
    char mPad34[4];              // 0x034 unresolved live-play state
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
    char mPad64[0x80 - 0x64];     // 0x064 unresolved live-play state
    int mUnk80;                   // 0x080 cleared when the ball holder takes the primary assignment
    char mPad84[0xA4 - 0x84];     // 0x084..0x0A3 layout before the selected fielder is unresolved
    int mSelectedFielderSlot;     // 0x0A4 -1 when none is selected
    float mUnkA8;                 // 0x0A8 selected fielder time read by a catch goal
    char mPadAC[0xC0 - 0xAC];     // 0x0AC prediction position and unresolved surrounding state
    BaseFielderAssignments mBaseAssignmentsC0; // 0x0C0 four-word prefix indexed by base
    char mPadD0[0xD4 - 0xD0];    // 0x0D0 retail vtable slot completing the first assignment record
    BaseFielderAssignments mBaseAssignmentsD4; // 0x0D4 four-word prefix cleared on reassignment
    char mPadE4[0x1B8 - 0xE4];    // 0x0E4 second record's retail vtable slot, then unknown state
    int mTrackedFielderSlot;      // 0x1B8 -1 when unassigned
    int mAlternateFielderSlot;    // 0x1BC -1 when unassigned
    int mUnk1C0;                  // 0x1C0 word recorded with the alternate slot
    int mUnk1C4;                  // 0x1C4 value returned for the tracked slot
    char mPad1C8[4];              // 0x1C8..0x1CB role of the word before the third slot is unknown
    int mUnk1CC;                  // 0x1CC separate assignment slot, -1 when unassigned
    int mUnk1D0;                  // 0x1D0 word recorded with the third slot
    char mPad1D4[0x2B4 - 0x1D4]; // 0x1D4 other state before runner selection is unmodeled
    FielderRunnerSelection mRunnerSelection; // 0x2B4 runner selection through the four records
    char mPad618[0x6B8 - 0x618];  // 0x618 runner subsection's retail vtable, then unknown state
    FielderPositionRecord mPositions[9];  // 0x6B8 indexed by defensive slot
    FielderAssignmentState mAssignments[9]; // 0x9F4 indexed by defensive slot
    char mPadA84[0xC78 - 0xA84]; // 0xA84 state before the predicted event time is unmodeled
    float mPredictedBallEventTime; // 0xC78 scene time for a predicted ball event
    char mPadC7C[0xC88 - 0xC7C]; // 0xC7C state before the action base is unmodeled
    int mActionBase;              // 0xC88 -1 when no base has been selected
    int mActionTable;             // 0xC8C chooses the action table for mode 3
    char mPadC90[0xCA8 - 0xC90];  // 0xC90 state before the task records is unmodeled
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

// The assignment options prefix used by the private fielder AI.
struct FieldingAssignmentOptions {
    void EnableOptions(int mask);
    void Disable();

    cLivePlayAI* mLivePlay;  // 0x00 shared live-play state
    float mScheduledTime;  // 0x04 time updated when the option list is built
};

// What one fielder is to do next, turned into animation actions by CreateFielderAction. The name
// is ours. In progress: the members no reconstructed code tells apart keep their offsets.
struct cFielderCommand {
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

// The fielder AI's private state. The name follows EA's source path and the offsets come from the
// selection methods. In progress: the alignment base, parts of the live-play state and the
// fielder selection lists are known.
class cFielderAIPrivate : public cDefensiveAlignments {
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

    friend class cFielderAI;
    friend struct FieldingState;

    // The scene constructor stays private while the remaining virtual bases are unresolved.
    cFielderAIPrivate(cScene* scene);

    cLivePlayAI* mLivePlay;        // 0x09C live-play state with the scene at +0
    FieldingAssignmentOptions mAssignmentOptions; // 0x0A0 live-play assignment options
    char mPadA8[4];               // 0x0A8 unresolved live-play state
    int mRecentFielderSlot;       // 0x0AC -1 until a player is recorded
    int mPreviousFielderSlot;     // 0x0B0 -1 until a second player is recorded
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
    char mPad134[0x160 - 0x134];   // 0x134 unresolved live-play state
    float mControlInput;          // 0x160 last reading from the fielding controller
    char mPad164[4];             // 0x164 unresolved live-play state
    int mMode;                    // 0x168 controls the mode dispatch
    char mPad16C[0x778 - 0x16C];  // 0x16C unresolved bases and state
    float mMode4Countdown;        // 0x778 time remaining in mode 4
    char mPad77C[0x78C - 0x77C];  // 0x77C unresolved live-play state
    int mUnk78C;                  // 0x78C fielder state code consulted by the AI manager
    char mPad790[0x794 - 0x790];  // 0x790 unresolved live-play state
    int mSecondaryFielderCount;    // 0x794
    int mPrimaryFielderCount;      // 0x798
    int mSecondaryFielderSlots[3]; // 0x79C
    int mPrimaryFielderSlots[3];   // 0x7A8
    int mFieldingDistanceCached;  // 0x7B4 zero until the distance has been computed
    float mFieldingDistance;      // 0x7B8 negative when the cached distance is unavailable
};

#endif
