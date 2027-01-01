// liveplaydata.h: what the parts of the live-play AI share. The names are ours.
#ifndef LIVEPLAYDATA_H
#define LIVEPLAYDATA_H

#include "common/ai/fielder/fielderslotrules.h"
#include "common/ai/fielder/liveplaytasks.h"
#include "realcore/realmath.h"

class cBallActor;
class cFielderAIPrivate;
class cPlayer;
class cTPScene;

// The position and arrival time stored for one of the nine defensive slots.
// In progress: the purposes of the other reset fields remain open.
struct FielderPositionRecord {
    FielderPositionRecord() { Reset(); }
    void Reset();

    int mUnk0;                    // 0x00 1 if they can catch the ball in the air
    int mUnk4;                    // 0x04 1 if a wall or something in the ballpark cuts that short
    COORD3 mUnk8;                 // 0x08 where they catch it
    float mUnk14;                 // 0x14 scene time when they get there, or -1
    float mUnk18;                 // 0x18 and when the ball does, or -1
    int mUnk1C;                   // 0x1C their place in the order of getting there, from 0, or -1
    COORD3 mPosition;             // 0x20 where the ball passes nearest to them, in inches
    float mArrivalTime;           // 0x2C scene time when it is there, or -1
    float mUnk30;                 // 0x30 how near that is, or -1
    int mUnk34;                   // 0x34 their place in the order of nearness, from 0, or -1
    COORD3 mUnk38;                // 0x38 where they can first get to the ball
    float mUnk44;                 // 0x44 scene time when they do, or -1
    int mUnk48;                   // 0x48 their place in that order, from 0, or -1
    int mUnk4C;                   // 0x4C 1 if the ball is still in the air there
    float mUnk50;                 // 0x50 seconds of extra delay, 0.05 to 0.15
    float mUnk54;                 // 0x54 seconds they take to react to the ball
    int mUnk58;                   // 0x58 the ePace they go there with, kPaceAllOut for a dive
};

// Two indices and two flags consulted when reevaluating the fielder's assignments.
// In progress: the two assignments and flags have unresolved roles.
struct FielderAssignmentState {
    FielderAssignmentState() { Reset(); }
    void Reset();

    int mUnk0;                    // 0x00 -1 when unassigned
    int mUnk4;                    // 0x04 -1 when unassigned
    int mFlag;                    // 0x08 cleared on reset
    int mOtherFlag;               // 0x0C cleared on reset
};

// How soon the ball can be at each base, when each runner gets there, and what outs that makes. It
// is worked out once an update. The name is ours. In progress: some words have no known role.
struct LivePlayEstimates {
    LivePlayEstimates() { Reset(); }
    virtual ~LivePlayEstimates() {}
    void Reset();

    RunnerOutChance* GetOutChance(int slot) {
        if (slot < 9 || slot > 12)
            return 0;
        return &mOutChances[slot - 9];
    }

    RunnerForecast* GetRunner(int slot) {
        if (slot < 9 || slot > 12)
            return 0;
        return &mRunners[slot - 9];
    }

    float mTime;                 // 0x000 scene time when they were last worked out
    int mForceChance;            // 0x004 1 if a force can be tried for
    int mOutInTime;              // 0x008 1 if the ball beats any runner to their base
    int mUnkC;                   // 0x00C -1 on reset
    int mUnk10;                  // 0x010 -1 on reset
    int mRunnerCount;            // 0x014 the runners who may still be put out
    int mUnk18;                  // 0x018 counted with mRunnerCount
    BaseThrowTimes mThrowTimes[NUM_BASES]; // 0x01C
    BaseRunTimes mRunTimes[NUM_BASES]; // 0x0EC
    BaseCoverTimes mCoverTimes[NUM_BASES]; // 0x15C
    RunnerOutChance mOutChances[4]; // 0x1AC for field slots 9 through 12
    LivePlayUpdateMark mUnk2AC;  // 0x2AC the update they were last worked out in
    RunnerForecast mRunners[4];  // 0x2B4 for field slots 9 through 12
};

// The tasks a fielder can have, by FielderTask::mCode.
enum {
    NUM_FIELDER_TASKS = 50
};

// The plays the fielders cover, by cLivePlayData::mPlay, after EA's names for them (gPlayNames).
enum ePlay {
    PLAY_DEFAULT = 0,
    PLAY_STANDARD_PITCH,
    PLAY_SINGLE_LEFT_EMPTY,
    PLAY_SINGLE_LEFT_FIRST,
    PLAY_SINGLE_LEFT_SECOND_OR_LOADED,
    PLAY_SINGLE_LEFT_SECOND_THIRD,
    PLAY_FOUL_SINGLE_LEFT,
    PLAY_SINGLE_CENTER_EMPTY,
    PLAY_SINGLE_CENTER_FIRST,
    PLAY_SINGLE_CENTER_FIRST_THIRD,
    PLAY_SINGLE_CENTER_SECOND_OR_LOADED,
    PLAY_SINGLE_RIGHT_EMPTY,
    PLAY_SINGLE_RIGHT_FIRST,
    PLAY_SINGLE_RIGHT_SECOND_OR_LOADED,
    PLAY_SINGLE_RIGHT_THIRD,
    PLAY_SINGLE_RIGHT_FIRST_THIRD,
    PLAY_FOUL_SINGLE_RIGHT,
    PLAY_SINGLE_RIGHT_LOADED,
    PLAY_DOUBLE_LEFT_EMPTY,
    PLAY_DOUBLE_LEFT_FIRST,
    PLAY_DOUBLE_LEFT_SECOND,
    PLAY_DOUBLE_LEFT_THIRD,
    PLAY_DOUBLE_LEFT_SECOND_THIRD,
    PLAY_DOUBLE_LEFT_RUNNERS,
    PLAY_DOUBLE_LEFT_LINE_EMPTY,
    PLAY_DOUBLE_LEFT_LINE_RUNNERS,
    PLAY_FOUL_DOUBLE_LEFT,
    PLAY_DOUBLE_RIGHT_EMPTY,
    PLAY_DOUBLE_RIGHT_RUNNERS,
    PLAY_DOUBLE_RIGHT_LINE_EMPTY,
    PLAY_DOUBLE_RIGHT_LINE_RUNNERS,
    PLAY_FOUL_DOUBLE_RIGHT,
    PLAY_FLY_LEFT_EMPTY,
    PLAY_FLY_LEFT_FIRST,
    PLAY_FLY_LEFT_SECOND,
    PLAY_FLY_LEFT_THIRD,
    PLAY_FLY_LEFT_SECOND_THIRD,
    PLAY_FLY_RIGHT_EMPTY,
    PLAY_FLY_RIGHT_FIRST,
    PLAY_FLY_RIGHT_SECOND,
    PLAY_FLY_RIGHT_THIRD,
    PLAY_FLY_RIGHT_FIRST_THIRD,
    PLAY_FLY_RIGHT_SECOND_THIRD,
    PLAY_POP_LEFT_EMPTY,
    PLAY_POP_LEFT,
    PLAY_POP_LEFT_THIRD,
    PLAY_POP_CENTER,
    PLAY_POP_CENTER_THIRD,
    PLAY_POP_RIGHT_EMPTY,
    PLAY_POP_RIGHT,
    PLAY_POP_RIGHT_THIRD,
    PLAY_OVER_WALL_LEFT,
    PLAY_OVER_WALL_RIGHT,
    PLAY_BUNT_FIRST,
    PLAY_BUNT_SECOND_TO_FIRST,
    PLAY_BUNT_SECOND_TO_THIRD,
    PLAY_BUNT_THIRD,
    PLAY_STEAL_SECOND_CATCHER,
    PLAY_STEAL_THIRD_CATCHER,
    PLAY_STEAL_HOME_CATCHER,
    PLAY_STEAL_SECOND_PITCHER,
    PLAY_STEAL_THIRD_PITCHER,
    PLAY_STEAL_HOME_PITCHER,
    PLAY_PICKOFF_FIRST,
    PLAY_PICKOFF_SECOND,
    PLAY_PICKOFF_THIRD,
    PLAY_WILD_PITCH,
    PLAY_WILD_DROPPED_THIRD_STRIKE,
    PLAY_DROPPED_THIRD_STRIKE_LOOSE,
    PLAY_FIELDING_MINIGAME,
    NUM_PLAYS
};

// One entry on a fielder's live-play task list. In progress: most of its members have unknown roles.
struct FielderTask {
    FielderTask() { Reset(); }
    ~FielderTask() {}
    void Reset();

    void SetCode(int code, int kind)
    {
        mUnk4 = kind;
        mCode = code;
    }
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
    int GetCode() const { return mCode; }

    int mCode;                    // 0x00 code used to dispatch the task
    int mUnk4;                    // 0x04 cleared when made
    int mUnk8;                    // 0x08 2 when made
    int mUnkC;                    // 0x0C 2 when made
    int mUnk10;                   // 0x10 10 when made
    int mUnk14;                   // 0x14 cleared when made
    int mUnk18;                   // 0x18 cleared when made
    int mTargetBase;              // 0x1C base used when rebuilding the assignment, or -1
    int mUnk20;                   // 0x20 cleared when made
    int mUnk24;                   // 0x24 cleared when made
    cPlayer* mTargetPlayer;       // 0x28 player whose defensive slot supplies the target
    COORD3 mUnk2C;                // 0x2C gNoCoords until set
    COORD3 mUnk38;                // 0x38 gNoCoords until set
    COORD3 mUnk44;                // 0x44 gNoCoords until set
    COORD3 mUnk50;                // 0x50 gNoCoords until set
    COORD3 mUnk5C;                // 0x5C gNoCoords until set
    COORD3 mUnk68;                // 0x68 gNoCoords until set
    COORD3 mUnk74;                // 0x74 gNoCoords until set
    float mUnk80;                 // 0x80 cleared when resetting the first task's options
    float mUnk84;                 // 0x84 cleared when made
    float mUnk88;                 // 0x88 cleared when made
    float mUnk8C;                 // 0x8C cleared when made
    float mRemainingTime;         // 0x90 seconds before the assignment is rebuilt
    int mUnk94;                   // 0x94 cleared when made
    int mUnk98;                   // 0x98 cleared when made
    int mUnk9C;                   // 0x9C cleared when resetting the first task's options
    int mUnkA0;                   // 0xA0 cleared when made
    int mUnkA4;                   // 0xA4 set to 1 when resetting the first task's options
    int mUseSelectedCatchPoint;   // 0xA8 1 selects the shared catch point
    int mUnkAC;                   // 0xAC cleared when resetting the first task's options
    bool mUnkB0;                  // 0xB0 cleared when made
    int mBobbles;                 // 0xB4 1 when the fielder is to bobble the ball
    int mDrops;                   // 0xB8 1 when the fielder is to drop the ball
    int mFailsToCatch;            // 0xBC 1 when the fielder is to fail to catch the ball
    int mUnkC0;                   // 0xC0 cleared when made
    int mUnkC4;                   // 0xC4 cleared when made
    int mUnkC8;                   // 0xC8 eThrowZone bits of the throw, the center when made
    int mUnkCC;                   // 0xCC -1 when made
    int mUnkD0;                   // 0xD0 cleared when made
    int mUnkD4;                   // 0xD4 cleared when made
};

// Up to six tasks, the first mCount of them in use. The name is ours.
struct FielderTaskList {
    FielderTaskList() : mCount(0) {}
    void Clear()
    {
        for (int i = 0; i < mCount; i++)
            mTasks[i].~FielderTask();
        mCount = 0;
    }
    // Whether the first task is to cover a base or to back one up.
    bool IsForBase()
    {
        return mCount != 0 && (mTasks[0].mCode == 16 || mTasks[0].mCode == 17);
    }
    // Takes the first task off the list.
    void RemoveFirst()
    {
        mCount--;
        for (int i = 0; i < mCount; i++)
            mTasks[i] = mTasks[i + 1];
    }
    // Puts one more task on the list, which is emptied first when it is full.
    FielderTask* Add()
    {
        if (mCount > 5) {
            for (int i = 0; i < mCount; i++)
                mTasks[i].~FielderTask();
            Clear();
        }
        mTasks[mCount].Reset();
        FielderTask* task = &mTasks[mCount];
        mCount++;
        return task;
    }

    int mCount;                    // 0x00
    FielderTask mTasks[6];         // 0x04
};

// One fielder's current tasks. The live-play AI walks the active prefix.
struct FielderTaskRecord {
    FielderTaskRecord() {}
    // Ends every task on the list.
    void Clear() { mList.Clear(); }
    FielderTask* Add() { return mList.Add(); }

    FielderTaskList mList;         // 0x00
};

// The nine fielders' task lists. The name is ours.
struct FielderTaskLists {
    FielderTaskLists() {}
    FielderTaskRecord* Get(int slot) { return &mRecords[slot]; }
    // Ends every fielder's tasks.
    void Clear()
    {
        for (int slot = 0; slot < 9; slot++)
            mRecords[slot].Clear();
    }

    FielderTaskRecord mRecords[9]; // 0x00 by defensive slot
};

// What the fielder of an option would do. The names are ours.
enum eOptionKind {
    OPTION_CATCH = 1,       // catch the ball in the air
    OPTION_PICK_UP = 2,     // pick it up
    OPTION_CHASE = 3,       // go after it and miss, along with the best fielder or on a foul ball
    OPTION_WALL_CATCH = 4,  // take a ball back that is going over the wall
    OPTION_OVER_WALL = 6,   // see it go over the wall
    OPTION_COMEBACKER = 7   // stop a hard one through the middle, for the pitcher
};

// One of the options the live-play AI weighs when it gives out assignments: a fielder and what they
// would do about the ball.
struct AssignmentOption {
    AssignmentOption() { Clear(); }
    virtual ~AssignmentOption() {}
    void Clear()
    {
        mSlot = -1;
        mKind = 0;
        mTime = 0.0f;
        mRankTime = 0.0f;
        mDistance = 0.0f;
    }
    // What is done to each option when a full list starts again: nothing in this build.
    void Drop() {}

    int mSlot;                     // 0x00 the fielder, -1 when unset
    int mKind;                     // 0x04 what they would do, eOptionKind
    float mTime;                   // 0x08 scene time when they get to the ball
    float mRankTime;               // 0x0C that time with what counts against them
    float mDistance;               // 0x10 how far they have to go, in inches
};

// The options for the current play, the first mCount of them in use. The name is ours.
struct AssignmentOptionList {
    AssignmentOptionList() : mCount(0) {}
    void Clear()
    {
        for (int i = 0; i < mCount; i++)
            mOptions[i].AssignmentOption::~AssignmentOption();
        mCount = 0;
    }
    AssignmentOption* Get(int index) { return &mOptions[index]; }
    AssignmentOption* Add()
    {
        if (mCount > 8) {
            for (int i = 0; i < mCount; i++)
                mOptions[i].Drop();
            Clear();
        }
        mOptions[mCount].Clear();
        AssignmentOption* option = &mOptions[mCount];
        mCount++;
        return option;
    }

    int mCount;                    // 0x00
    AssignmentOption mOptions[9];  // 0x04
};

// The play chosen at a base. The name is ours.
struct LivePlayAction {
    LivePlayAction() { Reset(); }
    void Reset()
    {
        mBase = -1;
        mStealing = 0;
        mSafe = 0;
    }

    int mBase;                     // 0x0 -1 when no base has been selected
    int mStealing;                 // 0x4 set when a runner is stealing
    int mSafe;                     // 0x8 set when the runner beats a pickoff throw back
};

// Where and when each fielder can reach the live ball, and how the fielders compare. The name is
// ours. In progress: the members no reconstructed code tells apart keep their offsets.
struct LivePlayPredictions {
    LivePlayPredictions()
    {
        Reset();
        ClearStealTargets();
    }
    void Reset();
    // Forgets the steals at the bases. It also clears the two words past the list.
    void ClearStealTargets()
    {
        mStealTargets[0] = mStealTargets[1] = mStealTargets[2] = mStealTargets[4] = mStealTargets[5] = 0;
    }

    int mUnk0;                     // 0x000 cleared on reset
    int mUnk4;                     // 0x004 set once a fielder can get to the ball in the air
    int mUnk8;                     // 0x008 cleared on reset
    float mTime;                   // 0x00C scene time they were made at, or -1
    FielderPositionRecord mPositions[9];    // 0x010 indexed by defensive slot
    FielderAssignmentState mAssignments[9]; // 0x34C indexed by defensive slot
    LivePlayRank mUnk3DC[9];       // 0x3DC
    LivePlayRank mUnk448[9];       // 0x448 fielders sorted by time and distance
    LivePlayRank mUnk4B4[9];       // 0x4B4
    COORD3 mHighCatchPoint;        // 0x520 where the ball first comes down to ten feet
    COORD3 mLowCatchPoint;         // 0x52C and to six feet, or where its path ends
    COORD3 mTenFeetPoint;          // 0x538 where a batted ball comes down through ten feet
    COORD3 mFiveFeetPoint;         // 0x544 and through five feet
    COORD3 mVelocity;              // 0x550 the ball's, when they were made
    COORD3 mDirection;             // 0x55C of mVelocity, kept when the ball hardly moves
    COORD3 mStopPoint;             // 0x568 where the ball stops
    COORD3 mGroundPoint;           // 0x574 where it comes down, or else mStopPoint
    COORD3 mBallEventPoint;        // 0x580 where it hits something in the ballpark
    COORD3 mUnk58C;                // 0x58C where the first of those fielders does
    COORD3 mOverWallPoint;         // 0x598 where the ball goes over the wall
    COORD3 mWaitPoint;             // 0x5A4 where a fielder waits for a high ball
    float mFlightTime;             // 0x5B0 the ball's own time then, or -1
    float mSpeed;                  // 0x5B4 of mVelocity, in inches a second
    float mHighCatchTime;          // 0x5B8 when the ball is at mHighCatchPoint, or -1
    float mLowCatchTime;           // 0x5BC when it is at mLowCatchPoint, or -1
    float mTenFeetTime;            // 0x5C0 when the ball is at mTenFeetPoint, or -1
    float mFiveFeetTime;           // 0x5C4 when the ball is at mFiveFeetPoint, or -1
    float mStopTime;               // 0x5C8 scene time when it stops, or -1
    float mGroundTime;             // 0x5CC scene time when the ball comes down, or -1
    float mBallEventTime;          // 0x5D0 scene time for a predicted ball event, or -1
    float mOverWallTime;           // 0x5D4 scene time when it goes over the wall, or -1
    float mWaitTime;               // 0x5D8 when the ball gets there, or -1
    float mPeakHeight;             // 0x5DC of a batted ball in inches, else -12
    LivePlayAction mAction;        // 0x5E0
    int mStealTargets[4];          // 0x5EC set for each base a runner is stealing
};

// The fielders on the ball. The name is ours.
struct TrackedFielderSlots {
    TrackedFielderSlots() { Clear(); }
    virtual ~TrackedFielderSlots() {}
    void Clear()
    {
        mAlternateValue = -1;
        mTrackedValue = -1;
        mTrackedSlot = -1;
        mAlternateSlot = -1;
    }

    int mTrackedSlot;             // 0x00 -1 when unassigned
    int mAlternateSlot;           // 0x04 -1 when unassigned
    int mAlternateValue;          // 0x08 word recorded with the alternate slot
    int mTrackedValue;            // 0x0C value returned for the tracked slot
};

// One more fielder sent to the play. The name is ours.
struct AdditionalFielderSlot {
    AdditionalFielderSlot() { Clear(); }
    virtual ~AdditionalFielderSlot() {}
    void Clear()
    {
        mValue = -1;
        mSlot = -1;
    }

    int mSlot;                    // 0x00 -1 when unassigned
    int mValue;                   // 0x04 word recorded with the slot
};

// In how many seconds the ball can be at a base, kept from the last time it was worked out. The
// name is ours.
struct BaseTimeEstimate {
    BaseTimeEstimate() { Clear(); }
    virtual ~BaseTimeEstimate() {}
    void Clear()
    {
        mKnown = 0;
        mSecond = -1.0f;
        mFirst = -1.0f;
        mUpdate = 0;
    }

    int mKnown;                   // 0x00 set once it has been worked out
    float mSecond;                // 0x04 always the same as mFirst
    float mFirst;                 // 0x08
    unsigned int mUpdate;         // 0x0C the update of the live play it was worked out in
};

// The estimates for the four bases. The name is ours.
struct BaseTimeEstimates {
    BaseTimeEstimates() { Clear(); }
    virtual ~BaseTimeEstimates() {}
    void Clear()
    {
        for (int i = 0; i < 4; i++)
            mEntries[i].Clear();
        SetLastUpdate(0);
    }
    void SetLastUpdate(int update) { mLastUpdate = update; }
    int GetLastUpdate() { return mLastUpdate; }
    BaseTimeEstimate* Get(int base) { return &mEntries[base]; }

    BaseTimeEstimate mEntries[4]; // 0x00 by base
    int mLastUpdate;              // 0x50 the last update that worked one out
};

// A rundown: the two bases, each with its fielders, and the runner who is caught between them.
struct LivePlayRundown {
    LivePlayRundown() { Clear(); }
    virtual ~LivePlayRundown() {}

    struct Entry {
        Entry() { Clear(); }
        void Clear()
        {
            mUnk0 = -1;
            mUnk4 = -1;
            mUnk8 = -1;
        }

        int mUnk0;                    // 0x00 -1 on reset
        int mUnk4;                    // 0x04 -1 on reset
        int mUnk8;                    // 0x08 -1 on reset
    };

    void Clear()
    {
        mEntries[0].Clear();
        mEntries[1].Clear();
        mRunner = 0;
    }

    // The other of the two bases, or -1 when the base is neither.
    int GetOtherBase(int base)
    {
        if (base == mEntries[0].mUnk8)
            return mEntries[1].mUnk8;
        if (base == mEntries[1].mUnk8)
            return mEntries[0].mUnk8;
        return -1;
    }

    Entry mEntries[2];            // 0x00
    cPlayer* mRunner;             // 0x18 who is caught between the bases
};

// The state of the current play: how it started, who is on it and who covers which base. The name
// is ours. In progress: the members no reconstructed code tells apart keep their offsets.
struct LivePlaySituation {
    LivePlaySituation() { Reset(); }
    virtual ~LivePlaySituation() {}
    void Reset();
    void SelectFielder(int slot, float time, const COORD3& point);

    int mUnk0;                    // 0x000 live-play state code
    int mUnk4;                    // 0x004 the way the live play started, 0 to 4
    int mAssignmentOptionsActive; // 0x008 set while assignment options are active
    int mUnkC;                    // 0x00C -1 on reset
    int mUnk10;                   // 0x010 cleared when the ball holder takes the primary assignment
    int mUnk14;                   // 0x014 flag checked alongside the live-play state
    int mUnk18;                   // 0x018 1 on a foul ball, set by assignment option bit 0
    int mUnk1C;                   // 0x01C set by assignment option bit 2
    int mUnk20;                   // 0x020 set by assignment option bit 3
    int mUnk24;                   // 0x024 first flag in the paired state check
    int mUnk28;                   // 0x028 set by assignment option bit 5
    int mUnk2C;                   // 0x02C second flag in the paired state check
    int mUnk30;                   // 0x030 also set by assignment option bit 2
    int mUnk34;                   // 0x034 cleared on reset
    int mUnk38;                   // 0x038 cleared on reset
    int mUnk3C;                   // 0x03C cleared on reset
    int mInRundown;               // 0x040 1 while the fielders chase a runner caught between bases
    int mUnk44;                   // 0x044 cleared on reset
    int mUnk48;                   // 0x048 cleared on reset
    int mUnk4C;                   // 0x04C cleared on reset
    int mUnk50;                   // 0x050 1 when infielders run at a ball they can't cut off
    float mUnk54;                 // 0x054 role unknown
    int mUnk58;                   // 0x058 cleared on reset
    cPlayer* mHurtFielder;        // 0x05C the fielder the batted ball hurt, or 0
    int mHurtKind;                // 0x060 1 or 2: which kind of injury
    int mUnk64;                   // 0x064 cleared on reset
    int mPlayPriority;            // 0x068 an ePlayPriority
    int mUnk6C;                   // 0x06C cleared on reset
    int mUnk70;                   // 0x070 cleared on reset
    int mSelectedFielderSlot;     // 0x074 -1 when none is selected
    float mUnk78;                 // 0x078 selected fielder time read by a catch goal
    COORD3 mUnk7C;                // 0x07C starts at the field origin
    int mUnk88;                   // 0x088 -1 on reset
    float mUnk8C;                 // 0x08C -99.0 on reset
    BaseFielderAssignments mBaseAssignments90; // 0x090 who covers each base
    BaseFielderAssignments mBaseAssignmentsA4; // 0x0A4 cleared on reassignment
    cOutCandidates mOutCandidates; // 0x0B8 the outs the fielders may go for
    TrackedFielderSlots mTracked;  // 0x188 who is on the ball
    AdditionalFielderSlot mAdditional; // 0x19C
    AssignmentOptionList mOptions; // 0x1A8 the options for the current play
    LivePlayEstimates mEstimates; // 0x284 the outs that can be made
    TaskSlotPair mUnk5EC;          // 0x5EC
    BaseTimeEstimates mBaseTimes;  // 0x5FC when the ball can be at each base
    LivePlayRundown mRundown;      // 0x654 the rundown in progress
};

// The ball and the nine fielders of the side in the field. The name is ours.
class cDefensiveLineup {
public:
    cDefensiveLineup() : mScene(0) { ResetDefensiveRoster(); }
    cDefensiveLineup(cTPScene* scene) : mScene(scene) { ResetDefensiveRoster(); }

    cTPScene* GetScene() const { return mScene; }
    cBallActor* GetBall() const { return mBall; }
    cPlayer* GetDefender(int slot) const { return mDefenders[slot]; }
    void SetDefender(int slot, cPlayer* player) { *(mDefenders + slot) = player; }
    void LoadDefensiveRoster();
    void ResetDefensiveRoster();

    cTPScene* mScene;             // 0x00 the scene the play is in
    cBallActor* mBall;            // 0x04 the ball in play
    cPlayer* mDefenders[9];       // 0x08 by defensive slot
};

// Everything the parts of the live-play AI share about the play: the lineup, the situation, the
// predictions and each fielder's tasks. The name is ours.
class cLivePlayData : public cDefensiveLineup, public FielderSlotRules {
public:
    cLivePlayData() : mPlay(0), mFielderAI(0), mUnk3A68(0), mUnk3A6C(0) {}
    cLivePlayData(cTPScene* scene);
    virtual ~cLivePlayData() {}

    void Reset();
    void SetFielderAI(cFielderAIPrivate* ai);
    void SelectTaskFielder(int slot);
    LivePlaySituation* GetSituation() { return &mSituation; }
    int GetTaskCount(int slot) const { return mTasks.mRecords[slot].mList.mCount; }
    FielderTaskRecord* GetTasks(int slot) { return mTasks.Get(slot); }
    // Ends every fielder's tasks.
    void ClearTasks() { mTasks.Clear(); }
    void ClearUpdateCounts()
    {
        mUnk3A6C = 0;
        mUnk3A68 = 0;
    }
    // Counts a new play, whose updates are counted afresh.
    void AddPlay()
    {
        mUnk3A68++;
        mUnk3A6C = 0;
    }
    // The fielder the next tasks are for.
    cPlayer* GetTaskPlayer() { return GetDefender(mTaskFielderSlot); }
    int GetOutCount();
    bool IsUserFielding();
    void OnThrowTimeUnknown();
    bool IsSceneOptionMode1();
    bool IsSceneOptionMode2();
    bool IsBallHeldOrCatchImminent();
    bool HasTimeBeforeBallEvent(float window);

    LivePlaySituation mSituation; // 0x0030 how the play stands
    LivePlayPredictions mPredictions; // 0x06A8 who can reach the ball, and when
    int mPlay;                    // 0x0CA4 the play the fielders cover, an index into gPlayCoverage
    FielderTaskLists mTasks;      // 0x0CA8 what each fielder is to do
    int mTaskFielderSlot;         // 0x3A5C the currently selected slot, -1 when reset
    FielderTaskRecord* mTaskFielder;  // 0x3A60 selected record, 0 when reset
    cFielderAIPrivate* mFielderAI; // 0x3A64 used for defensive positions and assignment lists
    int mUnk3A68;                // 0x3A68 cleared with a roster change
    int mUnk3A6C;                // 0x3A6C cleared with a roster change
};

#endif
