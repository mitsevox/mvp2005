#ifndef LIVEPLAYTASKS_H
#define LIVEPLAYTASKS_H

#include "common/database/ingamedata/ingamestate.h"
#include "realcore/realmath.h"

class cFloatColor;
class cLivePlayData;
class cPlayer;

// Markers that show where the fielders go. This build draws nothing.
static inline void DrawDebugSphere(const COORD3&, const cFloatColor&, float)
{
}

static inline void DrawDebugCylinder(const COORD3&, const cFloatColor&, float, float)
{
}

static inline void DrawDebugLabel(const COORD3&, const cFloatColor&)
{
}

// The live-play update a result was worked out in, so it is worked out once an update. The name is
// ours.
class LivePlayUpdateMark {
public:
    LivePlayUpdateMark() { Clear(); }
    virtual ~LivePlayUpdateMark() {}
    void Clear() { SetUpdate(-1); }
    void SetUpdate(int update) { mUpdate = update; }
    int GetUpdate() { return mUpdate; }

private:
    int mUpdate;                 // 0x00 -1 before the first one
};

// What matters most to the fielders, by the inning and the score.
enum ePlayPriority {
    PRIORITY_NORMAL = 1,
    PRIORITY_OUTS = 2,           // a run does not hurt: the club in the field is well ahead
    PRIORITY_STOP_RUN = 3        // the next run may tie or win the game
};

// How the fielders get a runner out.
enum eOutKind {
    OUT_BY_THROW = 1,
    OUT_BY_RUN = 2               // the fielder with the ball runs to the base or the runner
};

// Up to three outs the fielders may go for, each a runner and a base, and the index of the one the
// live-play AI is considering. The name is ours.
// In progress: the roles of the surrounding state words are unresolved.
class cOutCandidates {
public:
    cOutCandidates() { ResetSelection(); }
    virtual ~cOutCandidates() {}

    // One out the fielders may go for. The name is ours.
    // In progress: the meanings of some result fields are unknown.
    struct Candidate {
        Candidate()
        {
            Reset();
            ClearFirstAndBatter();
        }
        void Reset();
        void ClearFirstAndBatter() { mFirstAndBatter = 0; }

        int mBase;               // 0x00 where to get the runner, -1 if there is no candidate
        int mKind;               // 0x04 an eOutKind
        float mMargin;           // 0x08 seconds the ball is there before the runner, 99.0 on reset
        int mInTime;             // 0x0C 1 if the ball gets there before the runner
        int mForced;             // 0x10 1 if the runner is forced to the base
        int mUnk14;              // 0x14 candidate result cleared on reset
        int mByRelay;            // 0x18 1 if the throw goes by way of another fielder
        int mUnk1C;              // 0x1C result value tested against 1
        int mFirstAndBatter;     // 0x20 1 for a double play on the runner from first and the batter
        cPlayer* mRunner;        // 0x24 0 if there is no candidate
        int mUnk28;              // 0x28 candidate field cleared to -1 on reset
        COORD3 mPoint;           // 0x2C where to run with the ball for OUT_BY_RUN, else gNoCoords
    };

    void Reset();
    void ResetSelection();

    void ClearFirstAndBatter();
    cPlayer* GetRunner();
    COORD3 GetPoint();
    int GetBase();
    int GetNextBase();
    int GetKind();
    int IsForced();
    float GetMargin();
    int IsByRelay();
    int GetUnk1C();
    int IsFirstAndBatter();
    void ClearNoOut() { mNoOut = 0; }
    int IsNotClose() { return mNotClose; }
    void SetUnk0(float value) { mUnk0 = value; }
    void SetCount(int count)
    {
        if (mUnkC0 == 1)
            mCount = count;
    }

private:
    friend class FieldingPredictor;
    friend class cLivePlayAI;

    float mUnk0;                 // 0x00 -99.0 on full reset
    int mCount;                  // 0x04 number of current candidates
    int mCurrent;                // 0x08 index of the chosen candidate
    Candidate mEntries[3];       // 0x0C
    int mNoOut;                  // 0xB4 1 when there is no runner left to put out
    int mNotClose;               // 0xB8 1 when the out is not close, or there is none
    int mUnkBC;                  // 0xBC 1 for an out in time, not a force, with one runner left
    int mUnkC0;                  // 0xC0 cleared on full reset
    LivePlayUpdateMark mUnkC4;    // 0xC4 cleared with the selection
};

// Two runners a double play may put out, in the order of the outs. The name is ours.
struct OutPair {
    OutPair()
    {
        mSlots[0] = mSlots[1] = -1;
        mMargins[0] = mMargins[1] = -1.0f;
    }

    int mSlots[2];               // 0x00 the runners' field slots
    float mMargins[2];           // 0x08 seconds the ball is there before each runner
};

// Where one runner is bound, and when they get there. The name is ours.
struct RunnerForecast {
    void Reset();
    RunnerForecast() { Reset(); }
    virtual ~RunnerForecast() {}

    int mBase;                  // 0x00 the base they are making for, -1 for none
    int mLastBase;              // 0x04 the last base they reached
    int mNextBase;              // 0x08 the base after mBase, or home
    int mForceBase;             // 0x0C the base they are forced to, or -1
    int mAdvancing;             // 0x10 1 if mBase is past mLastBase
    int mOffBase;               // 0x14 1 while they are on no base
    float mTime;                // 0x18 seconds to mBase, 99 on reset
    float mNextTime;            // 0x1C seconds to mNextBase, 99 on reset
    float mProgress;            // 0x20 how far they are to mBase, 0 to 1, -1 on reset
    cPlayer* mPlayer;           // 0x24 0 if nobody runs from this slot
};

// How long the ball takes to a base when the fielder who has it throws, straight there or by way of
// another fielder. All times are in seconds. The name is ours.
struct BaseThrowTimes {
    void Reset();
    BaseThrowTimes() { Reset(); }
    virtual ~BaseThrowTimes() {}

    int mByRelay;                // 0x00 1 if the relay is sooner
    int mUnk4;                   // 0x04 always the same as mByRelay
    int mDirect;                 // 0x08 1 if the straight throw is as soon
    float mTime;                 // 0x0C the sooner of the next two
    float mDirectTime;           // 0x10
    float mRelayTime;            // 0x14 99 when FindRelayMan finds no relay man
    float mFirstRelease;         // 0x18 until the ball leaves the hand, for the relay man
    float mFirstFlight;          // 0x1C until it reaches the relay man
    float mSecondRelease;        // 0x20 until the relay man lets it go
    float mSecondFlight;         // 0x24 from the relay man to the base
    float mDirectRelease;        // 0x28 until the ball leaves the hand, for the base
    float mDirectFlight;         // 0x2C until it reaches the base
};

// The out the fielders may make on one runner. The name is ours.
// In progress: nothing sets mUnk24 to anything but 0.
struct RunnerOutChance {
    RunnerOutChance() { Reset(); }
    virtual ~RunnerOutChance() {}
    void Reset();

    int mBase;                   // 0x00 where to get the runner, -1 for nowhere
    int mKind;                   // 0x04 an eOutKind, 0 on reset
    float mBallDistance;         // 0x08 from the ball to the base, squared
    int mInTime;                 // 0x0C 1 if the ball gets there before the runner
    cPlayer* mRunner;            // 0x10
    int mForced;                 // 0x14 1 if the runner is forced to the base
    int mClose;                  // 0x18 1 if ball and runner get there at about the same time
    int mNotClose;               // 0x1C 1 if one of them is there well before the other
    int mByRelay;                // 0x20 1 if the throw goes by way of another fielder
    int mUnk24;                  // 0x24 role unknown
    float mTime;                 // 0x28 seconds until a force is made, or -1
    float mMargin;               // 0x2C seconds the ball is there before the runner
    COORD3 mPoint;               // 0x30 where to run with the ball, gNoCoords for a throw
};

// How long the fielder who has the ball needs to run to a base or to its base path. The name is ours.
struct BaseRunTimes {
    void Reset();
    BaseRunTimes() { Reset(); }
    virtual ~BaseRunTimes() {}

    float mBaseTime;            // 0x00 seconds to the base, -99 on reset
    float mPathTime;            // 0x04 seconds to mPathPoint, -99 on reset
    COORD3 mPathPoint;          // 0x08 the nearest point on the path from the base before
    float mPathShare;           // 0x14 how far along the path that is, 0 to 1, -1 on reset
};

// When the fielder who covers a base gets there. The name is ours.
struct BaseCoverTimes {
    void Reset();
    BaseCoverTimes() { Reset(); }
    virtual ~BaseCoverTimes() {}

    float mTime;                // 0x00 in seconds, -99 on reset
    int mSlot;                  // 0x04 who covers the base, -1 on reset
    int mInTime;                // 0x08 1 if they get there before a throw does
    int mLate;                  // 0x0C 1 if they get there after it
};

// The fielder who covers each base. The name is ours.
struct BaseFielderAssignments {
    BaseFielderAssignments() { ClearAll(); }
    virtual ~BaseFielderAssignments() {}
    void ClearAll() { Reset(); }
    void Clear(int base);
    void Reset();
    int FindLastAssignedBase(int slot);

    // Returns -1 for a play with no base, just as for an unassigned base.
    int GetSlot(int base) const
    {
        if (base == -1)
            return -1;
        return mSlots[base];
    }
    void SetSlot(int base, int slot) { mSlots[base] = slot; }

    int mSlots[4];               // 0x00 -1 for an unassigned base
};

// One fielder or base in a live-play ranking. The primary score depends on the sort's caller.
struct LivePlayRank {
    LivePlayRank() { Reset(); }
    void Reset()
    {
        mSlot = -1;
        mScore = -1.0f;
        mDistance = 0.0f;
    }

    int mSlot;                   // 0x00 player or base slot
    float mScore;                // 0x04 primary sort value
    float mDistance;             // 0x08 distance used to break ties
};

// Puts the lowest score first, for qsort.
int CompareLivePlayScores(const void* left, const void* right);

// Slots or bases in order of a score. The name is ours.
struct LivePlayRanking {
    LivePlayRanking(cLivePlayData* data) : mData(data), mSorted(0) {}
    virtual ~LivePlayRanking() {}

    cLivePlayData* mData;        // 0x00 the play the ranking is about
    int mSorted;                 // 0x04 set once the ranking is in order
};

// The nine fielders in order of their distance to a point. The name is ours.
struct FielderRanking : public LivePlayRanking {
    FielderRanking(cLivePlayData* data);
    virtual ~FielderRanking() {}

    void SortByBallDistance(int nearestFirst);
    void SortByDistance(const COORD3& point, int nearestFirst);

    LivePlayRank mRanks[9];      // 0x0C
};

// One base in a ranking of the bases.
struct BaseRank {
    BaseRank() { Reset(); }
    void Reset()
    {
        mBase = -1;
        mScore = -1.0f;
        mDistance = 0.0f;
    }

    int mBase;                   // 0x00 -1 until set
    float mScore;                // 0x04 primary sort value
    float mDistance;             // 0x08 distance used to break ties
};

// The four bases in order of their distance from a fielder. The name is ours.
struct BaseRanking : public LivePlayRanking {
    BaseRanking(cLivePlayData* data);
    virtual ~BaseRanking() {}

    void SortByDistance(int slot);

    BaseRank mRanks[4];          // 0x0C
};

// One base ranked by the discrete result of evaluating a play.
struct LivePlayBaseRank {
    int mBase;                   // 0x00 base index
    int mRank;                   // 0x04 ranking from the play evaluation
};

// The two fielder slots of a task. The name is ours.
struct TaskSlotPair {
    TaskSlotPair() { Reset(); }
    virtual ~TaskSlotPair() {}
    void SetSlot(int index, int slot);
    void Reset();

    int mUnk0;                   // 0x00 cleared by the pair reset
    int mSlots[2];               // 0x04 -1 for an empty entry
};

#endif
