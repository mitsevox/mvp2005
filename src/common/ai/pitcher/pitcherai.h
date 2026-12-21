// pitcherai.h: cPitcherAI, the pitcher's AI. The class name is ours, read from EA's file name
// pitcherai.cpp (its asserts' __FILE__); this header's own path is not in the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef PITCHERAI_H
#define PITCHERAI_H

#include "gamelib/gamelib.h"
#include "realcore/realmath.h"
#include "common/ai/batter/batterai.h"
#include "common/animation/sceneobject.h"
#include "common/ai/general/countdown.h"
#include "common/ai/general/fieldpoints.h"
#include "common/animation/chooser.h"

class cScene;
class cPitchMeter;
class cAIManager;
class cPitcherAI;
class cPitcherAIState;
class cPitcherAIUnk440;
class cPitcherTunables;
class cBallActor;
class cGameEvent;
class cPickoffThrowEvent;
class cPlayer;

// Fractional position within a pitch tuning range. A collapsed range uses the lower endpoint.
inline float PitchRangePosition(float low, float value, float high)
{
    float range = high - low;
    return range > 0.0f ? (value - low) / range : 0.0f;
}

// Builds a corner of one of the CPU pitcher's aiming zones.
inline COORD2 PitchZoneCorner(float x, float y)
{
    COORD2 corner;
    corner.x = x;
    corner.y = y;
    return corner;
}

// The debug menu's "Override Pitch Accuracy" setting, and its "Pitch Accuracy", which replaces
// the pitch's accuracy while the setting is on.
extern int gOverridePitchAccuracy;
extern float gPitchAccuracy;

// The same pair for the pitch's effectiveness: "Override Pitch Effectiveness" and "Pitch
// Effectiveness".
extern int gOverridePitchEffectiveness;
extern float gPitchEffectiveness;
extern int gPitchSelectionPitchCounts[2];
extern float gPitchRatingScaleAtOne;
extern float gPitchRatingScaleAtSeven;

// In progress: the classes below are named for where they sit until what they hold is read.

// One of the 11 entries of cPitcherAIUnkList (0x34 bytes, vtable 0x80660E48).
class cPitcherAIUnkEntry {
public:
    int mGroup;             // 0x00 aim-zone group
    int mZone;              // 0x04 entry index in the aim-zone list
    int mPreferenceTier;   // 0x08 batter preference stored when the zone lists are rebuilt
    COORD2 mCorners[4];    // 0x0C target bounds
    int mUnk2C;             // 0x2C flag stored by setup

    cPitcherAIUnkEntry() {}
    virtual ~cPitcherAIUnkEntry() {}
    void FinishSetup();
    void SetZoneBounds(COORD2 first, COORD2 opposite, int zone, int group, int flags);
    void ChooseTarget(cScene* scene, COORD2* target, bool useBounds);
};

// Part of cPitcherAIUnk440 (0x2D8 bytes, vtable 0x80660E30): index arrays and list state,
// then 11 entries at +0x94.
class cPitcherAIUnkList {
public:
    int mUnk0[11];                      // 0x000 reset to -1
    int mUnk2C[11];                     // 0x02C reset to -1
    int mUnk58[11];                     // 0x058 reset to -1
    int mUnk84;                         // 0x084
    int mUnk88;                         // 0x088
    int mUnk8C;                         // 0x08C
    cScene* mScene;                     // 0x090
    cPitcherAIUnkEntry mEntries[11];    // 0x094
    cPitcherAIUnk440* mOwner;           // 0x2D0

    cPitcherAIUnkList(cScene* scene)
    {
        mScene = scene;
        Clear();
    }
    virtual ~cPitcherAIUnkList() {}

    void Clear();
    void RebuildZoneLists();
    void SetBounds(COORD2 inner, COORD2 outer, cPitcherAIUnk440* owner);
    cPitcherAIUnkEntry* GetUnk268();
    cPitcherAIUnkEntry* GetUnk29C();
    cPitcherAIUnkEntry* ChooseAlternateZone(int group);
    cPitcherAIUnkEntry* ChooseZone(int group);
    COORD2 ChooseTarget(int group);
    int GetEntryIndex(int pitch);
};

// A member of cPitcherAIState at 0x440 (0x2F4 bytes, vtable 0x80660E00); its constructor is
// 0x802376A0.
class cPitcherAIUnk440 {
public:
    int mUnk0;                  // 0x000
    cPitcherAIUnkList mList;    // 0x004
    cPitcherAIState* mState;    // 0x2DC
    cPitcherAI* mAI;            // 0x2E0
    cScene* mScene;             // 0x2E4
    float mUnk2E8;              // 0x2E8
    int mUnk2EC;                // 0x2EC

    cPitcherAIUnk440(cPitcherAIState* state, cPitcherAI* ai, cScene* scene);
    virtual ~cPitcherAIUnk440() {}

    // Stores the effectiveness used when mode 7 prepares a delivery.
    void SetSelectionEffectiveness(float value) { mUnk2E8 = value; }

    void Reset();
    void Unk8023A7F4();
    bool Unk80239448();
    bool Unk802398D4();
    bool UsesAlternateChoice();
    void Unk80238ECC(COORD2* target, int* pitch);
    void Unk80239AE0(int* pitch);
    void Unk80239040(COORD2* target);
    void Unk8023A6C8(int pitch);
    void SetCPUAccuracy();
    bool ChooseUniformAim(COORD2* target);
    float SampleStaminaAdjustment(int pitch);
    bool ChooseRandomAimOffset(COORD2* target);
    int CheckUnk7C(int*);
    float GetUnkZero();
    int CheckUnkAlt();
    void ClearUnk0();
};

// The state's member at +0x38 (0x3F8 bytes): a pointer back to the state, two 0x1F8-byte
// blocks, then the scene. Its constructor is at 0x8022FF2C.
class cPitcherAIUnk38 {
public:
    // One 0x2C-byte pitch table entry. In progress: the omitted fields are marked below.
    struct PitchEntry {
        int mPitch;             // 0x00 pitch code
        float mUnk4;            // 0x04 cleared by the constructor
        float mUnk8;            // 0x08 read for the pitch's report at 0x80235C74
        float mSpeed;           // 0x0C average speed in miles per hour
        float mUnk10;           // 0x10 cleared by the constructor
        int mSide;              // 0x14 team index, or 2 before assignment
        int mEventWord;         // 0x18 carried in the pitch-release event
        int mUnk1C;             // 0x1C initialized to -1
        float mBaseScore;       // 0x20 selection score before the side has thrown five pitches
        float mLateScore;       // 0x24 term that gains weight as more pitches are thrown
        int mWeightIndex;       // 0x28 selection weight index

        PitchEntry() { Reset(); }
        PitchEntry(int pitch, float unk4, float unk8, float speed, float unk10, float baseScore)
        {
            Reset();
            mPitch = pitch;
            mUnk4 = unk4;
            mUnk8 = unk8;
            mSpeed = speed;
            mUnk10 = unk10;
            mBaseScore = baseScore;
        }

        // Leaves the pitch unassigned, with default score weights.
        void Reset();

        float GetSelectionScore() const;
        float GetBaseScore() const { return mBaseScore; }
        void SetBaseScore(float score) { mBaseScore = score; }
        void SetLateScore(float score) { mLateScore = score; }
    };

    // One weighted selection candidate. The arrays are indexed by candidate number.
    struct WeightedPitch {
        int mIndex;
        float mWeight;
        float mUnk8;
    };

    // Five 0x2C-byte pitch entries start at +0x4 in each side's table.
    struct PitchTable {
        cPitcherAIState* mState; // 0x000 state used to build the table
        PitchEntry mEntries[5]; // 0x004 pitch records
        WeightedPitch mAll[5];       // 0x0E0 regular weighted selection
        WeightedPitch mGroup1[5];    // 0x11C first filtered selection
        WeightedPitch mGroup2[5];    // 0x158 second filtered selection
        WeightedPitch mCloseScores[5]; // 0x194 entries within the score threshold
        int mPitchCount;       // 0x1D0
        int mGroup1Count;      // 0x1D4
        int mGroup2Count;      // 0x1D8
        int mCloseScoreCount;  // 0x1DC
        float mSelectionScoreSum; // 0x1E0 running sum as pitches are appended
        float mGroup1Score;    // 0x1E4 sum of scores in the first filtered group
        float mGroup2Score;    // 0x1E8 sum of scores in the second filtered group
        float mUnk1EC;         // 0x1EC cleared on each close-score selection
        float mAverageSpeed;    // 0x1F0 mean of the entries' speeds, with a minimum of 50
        float mAverageSelectionScore; // 0x1F4 mean of the entries' selection scores, with a minimum of 0

        // Starts with default pitch records until the owner supplies its state.
        PitchTable() { Reset(0); }

        void FinishUpdate();
        void FinishRefresh();
        void Reset(cPitcherAIState* state);
        void Update();
        void Refresh(int side);
        void AppendPitch(const PitchEntry* entry);
        void FindCloseScores();
        void BuildPitchGroup();
        void BuildOtherPitchGroup();
        void SortBySelectionScore();
    };

    cPitcherAIState* mState;    // 0x000
    PitchTable mTables[2];     // 0x004
    cScene* mScene;             // 0x3F4

    cPitcherAIUnk38(cPitcherAIState* state);
    void SetState(cPitcherAIState* state, int side);
    int GetPitchCount(int side);
    void GetPitchEntry(int side, int index, PitchEntry* entry, int useDefaults);
    void FindPitchEntry(int side, int pitch, PitchEntry* entry);
    void ChoosePitch(int side, PitchEntry* entry);
    void ChooseCloseScorePitch(int side, PitchEntry* entry);
    void ChooseGroupPitch(int side, PitchEntry* entry);
    void ChooseOtherGroupPitch(int side, PitchEntry* entry);
    void AppendPitchAndRefreshScores(int side, PitchEntry entry);
    // The average of the side's pitch speeds.
    float GetAverageSpeed(int side) { return mTables[side].mAverageSpeed; }
    void FinishRefresh(int side);
    void Update(int side);
    void Refresh(int side);
};

inline void cPitcherAIUnk38::PitchEntry::Reset()
{
    mWeightIndex = 1;
    mSide = 2;
    mPitch = 0;
    mUnk1C = -1;
    mBaseScore = 0.0f;
    mUnk8 = 0.0f;
    mUnk10 = 0.0f;
    mSpeed = 0.0f;
    mUnk4 = 0.0f;
    mLateScore = 1.0f;
}

// The state's member at +0x734 (4 bytes): it keeps the scene. Its constructor is at 0x802361C0.
class cPitcherAIUnk734 {
public:
    cScene* mScene;             // 0x0

    cPitcherAIUnk734(cScene* scene);
    void Reset();
    void RollPitchInjury(float speed, int spot);
    void CheckPitcherStaminaInjury(float threshold);
};

// The pitcher's state, which cPitcherAI makes and owns (0x73C bytes).
class cPitcherAIState {
public:
    cScene* mScene;             // 0x000
    cPitcherAI* mAI;            // 0x004
    int mUnk8;                  // 0x008 0 on reset; other pitcherai.cpp code sets it
    int mUnkC;                  // 0x00C
    float mEffectiveness;       // 0x010 the pitch's effectiveness
    float mAccuracy;            // 0x014 the pitch's accuracy; signed, and readers use its size
    int mUnk18;                 // 0x018 0 on reset
    int mUnk1C;                 // 0x01C
    COORD2 mUnk20;              // 0x020
    COORD2 mTarget;             // 0x028 where the pitch goes
    COORD2 mAim;                // 0x030 +0x20 copied in; the pitch checks compare it with mTarget
    cPitcherAIUnk38 mUnk38;     // 0x038
    int mUnk430;                // 0x430
    int mUnk434;                // 0x434
    cCountdown mCountdown;      // 0x438
    cPitcherAIUnk440 mUnk440;   // 0x440
    cPitcherAIUnk734 mUnk734;   // 0x734
    cPitcherTunables* mTunables; // 0x738 the record named "pitcher"

    cPitcherAIState(cPitcherAI* ai, cScene* scene);
    void Clear();
    void Reset();
    void SetUnk8(int value);
    cBallActor* GetBall();
    bool IsUnk1COne();
    void InitiatePitch();
    int UpdatePitchSelection();
    void PrepareDelivery();
    cPlayerAction* CreateWindupActions();
    bool Unk80232084();
    void ChooseUnusedPitch(int side, int* pitch, float* speed, float* angle);
    void FillRepertoire(int side, cPlayer* pitcher);
    void RefreshSide(int side);
    void BuildPlayerRepertoire(cPlayer* pitcher);
    void RefreshPitcher(int side, bool update);
    void OnPitcherSubstitution(int side, cPlayer* incoming, cPlayer* outgoing);
    COORD3 GetPitchDirection();
    bool AllowsPitchLocation(const COORD2*);
    void PrepareCPUPitch();
    int UpdateMeterAim();
    void UpdateDeliveryMeter();
    void Unk802349E8();
    void Unk80233444();
    void BuildDefaultPitchRepertoire(cPlayer* pitcher);
    // Keeps the delivery override with the CPU's other selection state.
    void SetSelectionEffectiveness(float value) { mUnk440.SetSelectionEffectiveness(value); }

    // The pitch's accuracy, or the debug menu's while its "Override Pitch Accuracy" is on.
    float GetAccuracy() {
        if (gOverridePitchAccuracy)
            return gPitchAccuracy;
        return mAccuracy;
    }

    // The pitch's effectiveness, or the debug menu's while its "Override Pitch Effectiveness" is
    // on.
    float GetEffectiveness() {
        if (gOverridePitchEffectiveness)
            return gPitchEffectiveness;
        return mEffectiveness;
    }
};

// The pitcher's AI, made by the AI manager (0x84 bytes, vtable 0x80660D80). It keeps the
// pitcher's state in mState.
class cPitcherAI : public cAIBase {
public:
    // The pitch's meter input and the pitch codes currently offered by the AI.
    struct DeliveryInput {
        int mUnk0;             // 0x00 gates the lead-off response
        int mPitch;            // 0x04 pitch code the user picked
        int mUnk8;             // 0x08
        int mUnkC;             // 0x0C
        int mPitchSelected;    // 0x10 1 once a pitch is picked
        float mEffectiveness;  // 0x14 copied to the pitch state during delivery
        float mAccuracy;       // 0x18 copied to the pitch state during delivery
        float mUnk1C;          // 0x1C
        int mUnk20;            // 0x20 gates the lead-off response
        char mPad24[4];       // 0x24 layout not yet read
        int mUnk28;            // 0x28
        int mUnk2C;            // 0x2C gates the lead-off response
        int mUnk30;            // 0x30 gates the lead-off response
        int mUnk34;            // 0x34
        int mDeliveryReady;   // 0x38 set by event 0x3D
        int mPitchCount;      // 0x3C number of offered pitch codes
        int mPitches[5];      // 0x40 offered pitch codes

        void Reset();
    };

    cPitcherAIState* mState;    // 0x04
    cAIManager* mManager;       // 0x08
    DeliveryInput mDelivery;   // 0x0C input and available pitches for the current delivery
    int mUnk60;                 // 0x60 0 on reset; other pitcherai.cpp code sets it to 0 or 1
    int mUnk64;                    // 0x64 cleared when the countdown is started
    unsigned short mDeliveryCount; // 0x68 advanced by the pitch delivery hook
    char mPad6A[2];                // 0x6A layout not yet read
    float mUnk6C;                  // 0x6C set to -1 on the countdown event
    int mUnk70;                    // 0x70 cleared when the AI is reset
    int mUnk74;                    // 0x74 cleared when the AI is reset
    int mUnk78;                    // 0x78 cleared when the countdown is started
    int mUnk7C;                    // 0x7C
    int mUnk80;                    // 0x80 set once the pitcher has thrown to a base

    cPitcherAI(cAIManager* manager, cScene* scene);
    virtual void EnterGame();
    virtual ~cPitcherAI();

    void Reset();
    void Restart();
    void RefreshPitcher(int side);
    void RefreshBullpenPitchers(int side);
    float GetCountdownSeconds();
    bool UseStretch();
    COORD2 GetTarget();
    bool IsWithin(const COORD2* v, float range);
    bool IsOnEdge(const COORD2* v);
    bool AreCloseOnEdge(const COORD2* a, const COORD2* b);
    bool IsExtremeAccuracy();
    bool IsGoodAimOutTargetOut();
    bool IsAimInTargetOut();
    bool IsAimOnEdgeTargetOut();
    bool IsExtremeTargetOut();
    bool IsGoodAimInTargetIn();
    bool IsAimOutTargetIn();
    bool IsCloseOnEdgeTargetIn();
    bool IsExtremeTargetIn();
    bool IsNotGoodAccuracy();
    int GetUnk430();
    void SetUnk60(int value);
    int GetUnk18();
    void SetUnk18();
    void ClearUnk18();
    COORD2 GetPitchTarget();
    COORD2 GetUnk20();
    COORD2 GetAim();
    int GetUnk8();
    // The controller input for the current delivery.
    DeliveryInput* GetDelivery() { return &mDelivery; }
    cPitcherAIUnk38* GetPitchTables();
    void UpdateState3();
    void HandleEvent(int event, cGameEvent* payload, int value);
    void ClearUnk8();
    void ClearUnkCAndUnk18();
    void OnRosterChange(int side, cPlayer* incoming, cPlayer* outgoing);
    void SetSelectionEffectiveness(float value);
    bool IsBatterTransitionReady();
    int Unk80234E44();
    void UpdateState0();
    void UpdateState1();
    void UpdateState2();
    void UpdateDelivery();
    void UpdateSecondary();
    void OnEvent8017B5F4(int stealing);
    void OnEndOfPlay();
    int GetWindupTime(float* time);
    void ResetPitchList();
    void DisablePitcherModelPoseInMode2();
    void Unk8023533C();
    void StartPitchCountdown();
    void OnPickoffThrow(const cPickoffThrowEvent* event);
    void OnReleasePitch(const COORD3&);
    void NotifyRosterPitchers(int amount, int value, int skipCurrent);
    void OnEvent8017B6C0(int, int);
    void Unk8023590C();
    void RearmPitchCountdown();
    void OnRunnerIncreasesLead();
    COORD3 GetPitchDirection();
    void Unk80235EDC(float speed, int spot);
    void Unk80235F7C();
    void RefreshPitchList();
    void OrderPitchList(int* ordered, const int* pitches);
    void OnSetupPlay();
    float GetAveragePitchSpeed(int side);
    float GetPitchUnk8(int pitch);
    float GetPitchDelay();
    float GetAccuracy();
    float GetEffectiveness();
    float GetBasePitchScore(int side, int pitch);
    int GetPitchEventWord(int side, int pitch);
    int GetUnkC();
    int GetUnk4C(int unused, int index);
    int FindUnk4C(int unused, int value);
    cScene* GetScene();
};

// Reads the assigned controller's pitch choice into the delivery input.
extern "C" void fn_802FABC4(cPitchMeter* meter, int controller, cPitcherAI::DeliveryInput* input);

// Uses the assigned controller to update the pitch delivery input.
extern "C" void fn_802FAD5C(cPitchMeter* meter, int controller, cPitcherAI::DeliveryInput* input);

#endif
