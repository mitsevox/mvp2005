#ifndef LIVEPLAYTASKS_H
#define LIVEPLAYTASKS_H

#include "common/database/ingamedata/ingamestate.h"
#include "realcore/realmath.h"

class cLivePlayData;
class cPlayer;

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
            ClearUnk20();
        }
        void Reset();
        void ClearUnk20() { mUnk20 = 0; }

        int mBase;               // 0x00 where to get the runner, -1 if there is no candidate
        int mUnk4;               // 0x04 the kind of out
        float mUnk8;             // 0x08 compared with a number of seconds, 99.0 on reset
        int mUnkC;               // 0x0C candidate result cleared on reset
        int mUnk10;              // 0x10 result value tested against 1
        int mUnk14;              // 0x14 candidate result cleared on reset
        int mUnk18;              // 0x18 result value tested against 1
        int mUnk1C;              // 0x1C result value tested against 1
        int mUnk20;              // 0x20 result value cleared when the outs are worked out anew
        cPlayer* mRunner;        // 0x24 0 if there is no candidate
        int mUnk28;              // 0x28 candidate field cleared to -1 on reset
        COORD3 mPoint;           // 0x2C the saved runner's point for kind 2, else gNoCoords
    };

    void Reset();
    void ResetSelection();

    void ClearUnk20();
    cPlayer* GetRunner();
    COORD3 GetPoint();
    int GetBase();
    int GetNextBase();
    int GetUnk4();
    int GetUnk10();
    float GetUnk8();
    int GetUnk18();
    int GetUnk1C();
    int GetUnk20();
    void ClearUnkB4() { mUnkB4 = 0; }
    int GetUnkB8() { return mUnkB8; }
    void SetUnk0(float value) { mUnk0 = value; }

private:
    friend class FieldingPredictor;
    friend class cLivePlayAI;

    float mUnk0;                 // 0x00 -99.0 on full reset
    int mCount;                  // 0x04 number of current candidates
    int mCurrent;                // 0x08 index of the chosen candidate
    Candidate mEntries[3];       // 0x0C
    int mUnkB4;                  // 0xB4 cleared on selection reset
    int mUnkB8;                  // 0xB8 cleared on selection reset
    int mUnkBC;                  // 0xBC cleared on selection reset
    int mUnkC0;                  // 0xC0 cleared on full reset
    LivePlayUpdateMark mUnkC4;    // 0xC4 cleared with the selection
};

// One entry in the four-record live-play task array. The name records its stride.
// In progress: the precise role of the task fields is unresolved.
struct BaseTaskRecord2C {
    void Reset();
    BaseTaskRecord2C() { Reset(); }
    virtual ~BaseTaskRecord2C() {}

    int mUnk0;                  // 0x00 -1 on reset
    int mUnk4;                  // 0x04 -1 on reset
    int mUnk8;                  // 0x08 -1 on reset
    int mUnkC;                  // 0x0C -1 on reset
    int mUnk10;                 // 0x10 cleared on reset
    int mUnk14;                 // 0x14 cleared on reset
    float mUnk18;               // 0x18 99.0 on reset
    float mUnk1C;               // 0x1C 99.0 on reset
    float mUnk20;               // 0x20 -1.0 on reset
    cPlayer* mPlayer;           // 0x24 0 until a player is assigned
};

// One entry in a four-record live-play table. The name records its stride.
// In progress: these fields are known from the reset, but their uses are unresolved.
struct BaseTaskRecord34 {
    void Reset();
    BaseTaskRecord34() { Reset(); }
    virtual ~BaseTaskRecord34() {}

    int mUnk0;                   // 0x00 cleared on reset
    int mUnk4;                   // 0x04 cleared on reset
    int mUnk8;                   // 0x08 cleared on reset
    float mUnkC;                 // 0x0C -99.0 on reset
    float mUnk10;                // 0x10 -99.0 on reset
    float mUnk14;                // 0x14 -99.0 on reset
    float mUnk18;                // 0x18 -99.0 on reset
    float mUnk1C;                // 0x1C -99.0 on reset
    float mUnk20;                // 0x20 -99.0 on reset
    float mUnk24;                // 0x24 -99.0 on reset
    float mUnk28;                // 0x28 -99.0 on reset
    float mUnk2C;                // 0x2C -99.0 on reset
};

// One saved runner entry. Its four-entry table precedes the BaseTaskRecord2C table.
// In progress: the meaning of the selected values and the remaining fields is unresolved.
struct SavedRunnerRecord {
    SavedRunnerRecord() { Reset(); }
    virtual ~SavedRunnerRecord() {}
    void Reset();

    int mSlot;                   // 0x00 returned when this entry qualifies
    int mKind;                   // 0x04 compared with 2 by the saved-runner lookup
    float mUnk8;                 // 0x08 value compared against the cutoff
    int mUnkC;                   // 0x0C must equal 1 for the saved-runner lookup
    int mUnk10;                  // 0x10 cleared on reset
    int mUnk14;                  // 0x14 must equal 1 for the saved-runner lookup
    int mUnk18;                  // 0x18 cleared on reset
    int mUnk1C;                  // 0x1C cleared on reset
    int mUnk20;                  // 0x20 cleared on reset
    cPlayer* mUnk24;             // 0x24 cleared on reset
    float mUnk28;                // 0x28 -99.0 on reset
    float mUnk2C;                // 0x2C -99.0 on reset
    COORD3 mPoint;               // 0x30 gNoCoords until set
};

// A live-play task record with a field position. The name records its stride.
// In progress: the values accompanying the position are unresolved.
struct BaseTaskRecord1C {
    void Reset();
    BaseTaskRecord1C() { Reset(); }
    virtual ~BaseTaskRecord1C() {}

    float mUnk0;                // 0x00 -99.0 on reset
    float mUnk4;                // 0x04 -99.0 on reset
    COORD3 mPoint;              // 0x08 gNoCoords until set
    float mUnk14;               // 0x14 -1.0 on reset
};

// The smaller live-play task record. The name records its stride.
// In progress: the precise role of the task fields is unresolved.
struct BaseTaskRecord14 {
    void Reset();
    BaseTaskRecord14() { Reset(); }
    virtual ~BaseTaskRecord14() {}

    float mUnk0;                // 0x00 -99.0 on reset
    int mUnk4;                  // 0x04 -1 on reset
    int mUnk8;                  // 0x08 cleared on reset
    int mUnkC;                  // 0x0C cleared on reset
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
