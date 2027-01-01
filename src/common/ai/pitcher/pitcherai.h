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

class cTPScene;
class cPitchMeter;
class cAIManager;
class cPitcherAI;
class cPitcherAIState;
class cPitchTables;
class cPitcherAICPU;
class cPitcherTunables;
class cBallActor;
class cGameEvent;
class cPickoffThrowEvent;
class cPlayer;

// EA's names for the parts of the plate, the counts and the regions a pitch is aimed at; the
// binary keeps the three lists of names (0x8061D198 and 0x8061D1F4) for the debug menu.
enum ePitcherZone {
    PITCHERZONE_MIDDLE,
    PITCHERZONE_LEFT,
    PITCHERZONE_RIGHT,
    PITCHERZONE_TOP,
    PITCHERZONE_BOTTOM,
    PITCHERZONE_UPPERLEFT,
    PITCHERZONE_UPPERRIGHT,
    PITCHERZONE_LOWERLEFT,
    PITCHERZONE_LOWERRIGHT,
    PITCHERZONE_OUTER_OBVIOUSBALL,
    PITCHERZONE_UIIW_OBVIOUSBALL
};

// Balls, then strikes.
enum ePitchCount {
    PITCHCOUNT_00,
    PITCHCOUNT_10,
    PITCHCOUNT_20,
    PITCHCOUNT_30,
    PITCHCOUNT_01,
    PITCHCOUNT_11,
    PITCHCOUNT_21,
    PITCHCOUNT_31,
    PITCHCOUNT_02,
    PITCHCOUNT_12,
    PITCHCOUNT_22,
    PITCHCOUNT_32
};

enum ePitchRegion {
    PITCHREGION_DOWNTHEMIDDLE,
    PITCHREGION_RANDOMINZONE,
    PITCHREGION_NONE,
    PITCHREGION_HOT,
    PITCHREGION_WARM,
    PITCHREGION_COLD,
    PITCHREGION_LEFT,
    PITCHREGION_MIDDLE,
    PITCHREGION_RIGHT,
    PITCHREGION_BALL,
    PITCHREGION_UIIW_BALL
};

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
extern bool gOverridePitchAccuracy;
extern float gPitchAccuracy;

// The same pair for the pitch's effectiveness: "Override Pitch Effectiveness" and "Pitch
// Effectiveness".
extern bool gOverridePitchEffectiveness;
extern float gPitchEffectiveness;
extern int gPitchSelectionPitchCounts[2];
extern float gPitchRatingScaleAtOne;
extern float gPitchRatingScaleAtSeven;

// One of the zones in and around the plate that a pitch is aimed at.
class cPitchZone {
public:
    int mRegion;            // 0x00 region the zone starts in
    int mZone;              // 0x04 one of ePitcherZone
    int mPreferenceTier;   // 0x08 batter preference stored when the zone lists are rebuilt
    COORD2 mCorners[4];    // 0x0C target bounds
    int mUnk2C;             // 0x2C flag stored by setup

    cPitchZone() {}
    virtual ~cPitchZone() {}
    void FinishSetup();
    void SetZoneBounds(COORD2 first, COORD2 opposite, int zone, int region, int flags);
    void ChooseTarget(cTPScene* scene, COORD2* target, bool useBounds);
};

// Where the batter is hot, warm and cold, and the 11 zones a pitch is aimed at.
class cPitchZones {
public:
    int mHotZones[11];                  // 0x000 zones the batter hits well, then -1
    int mWarmZones[11];                 // 0x02C
    int mColdZones[11];                 // 0x058
    int mHotCount;                      // 0x084
    int mWarmCount;                     // 0x088
    int mColdCount;                     // 0x08C
    cTPScene* mScene;                   // 0x090
    cPitchZone mEntries[11];    // 0x094
    cPitcherAICPU* mOwner;           // 0x2D0

    cPitchZones(cTPScene* scene)
    {
        mScene = scene;
        Clear();
    }
    virtual ~cPitchZones() {}

    void Clear();
    void RebuildZoneLists();
    void SetBounds(COORD2 inner, COORD2 outer, cPitcherAICPU* owner);
    cPitchZone* GetBallZone();
    cPitchZone* GetUIIWBallZone();
    cPitchZone* ChooseAlternateZone(int region);
    cPitchZone* ChooseZone(int region);
    COORD2 ChooseTarget(int region);
    int GetEntryIndex(int cell);
};

// What the CPU looks at when it decides where a pitch goes: the batter, the bases and the count.
class cPitchSituation {
public:
    cPitchSituation(cPlayer* batter, int first, int second, int third, int balls, int strikes)
    {
        Set(batter, first, second, third, balls, strikes);
    }
    virtual ~cPitchSituation() {}

    void Set(cPlayer* batter, int first, int second, int third, int balls, int strikes);

    cPlayer* mBatter;           // 0x00
    int mRunnerOnFirst;         // 0x04
    int mRunnerOnSecond;        // 0x08
    int mRunnerOnThird;         // 0x0C
    int mBalls;                 // 0x10
    int mStrikes;               // 0x14
};

inline void cPitchSituation::Set(cPlayer* batter, int first, int second, int third, int balls,
                                 int strikes)
{
    mBatter = batter;
    mRunnerOnFirst = first;
    mRunnerOnSecond = second;
    mRunnerOnThird = third;
    mBalls = balls;
    mStrikes = strikes;
}

// How the computer pitches: which pitch it throws to a batter and where it aims it.
class cPitcherAICPU {
public:
    int mHasRandomAim;          // 0x000 set once ChooseRandomAimOffset has given an aim
    cPitchZones mList;          // 0x004
    cPitcherAIState* mState;    // 0x2DC
    cPitcherAI* mAI;            // 0x2E0
    cTPScene* mScene;           // 0x2E4
    float mUnk2E8;              // 0x2E8
    int mUnk2EC;                // 0x2EC

    cPitcherAICPU(cPitcherAIState* state, cPitcherAI* ai, cTPScene* scene);
    virtual ~cPitcherAICPU() {}

    // Stores the effectiveness used when mode 7 prepares a delivery.
    void SetSelectionEffectiveness(float value) { mUnk2E8 = value; }

    void Reset();
    float GetBallChanceForBatter(const cPitchSituation& situation);
    int ChooseRegionEarly(const cPitchSituation& situation);
    void ScaleBallChance(float* chance);
    int ChooseRegionAhead(const cPitchSituation& situation);
    int ChooseRegionTwoBalls(const cPitchSituation& situation);
    int ChooseRegionThreeBalls(const cPitchSituation& situation);
    bool ShouldPitchAround();
    int ChooseRegion(const cPitchSituation& situation);
    COORD2 ChooseEasyAim();
    bool ChooseMiniGameAim(COORD2* target);
    void RaisePitchTipOff(COORD2* target);
    bool MissesZone();
    void PrepareForBatter();
    void ChooseDefaultPitch(int* pitch);
    void RollDelivery(int pitch);
    bool ShouldWalkBatter();
    bool IsWalkSituation();
    bool ShouldPitchOut();
    bool WantsPitchout();
    bool ChooseGridAim(COORD2* target, int* pitch);
    void ChoosePitch(int* pitch);
    bool ChooseAim(COORD2* target);
    void SetDelivery(int pitch);
    void SetCPUAccuracy();
    bool ChooseUniformAim(COORD2* target);
    float SampleStaminaAdjustment(int pitch);
    bool ChooseRandomAimOffset(COORD2* target);
    int IsPitchSelected(int*);
    float GetUnusedCountdownValue();
    int WantsToThrowAtBatter();
    void ClearAimMark();
};

// The pitcher's AI, made by the AI manager (0x84 bytes, vtable 0x80660D80). It keeps the
// pitcher's state in mState.
class cPitcherAI : public cAIBase {
public:
    // The pitch's meter input and the pitch codes currently offered by the AI.
    struct DeliveryInput {
        int mUnk0;             // 0x00 1 once the user has picked a pitch; gates the lead-off response
        int mPitch;            // 0x04 pitch code the user picked
        int mUnk8;             // 0x08 the control that raises the pitching meter while it is held
        int mUnkC;             // 0x0C the control that stops the meter's line, on the same button
        int mPitchSelected;    // 0x10 1 once a pitch is picked
        float mEffectiveness;  // 0x14 copied to the pitch state during delivery
        float mAccuracy;       // 0x18 copied to the pitch state during delivery
        float mUnk1C;          // 0x1C how far off the line stopped, in parts of the zone it hit
        int mUnk20;            // 0x20 1 for a pickoff throw; gates the lead-off response
        int mUnk24;            // 0x24 1 when the runner beats the pickoff throw back
        int mUnk28;            // 0x28 base of the pickoff the user asked for
        int mPitchout;         // 0x2C the user asked for a pitchout
        int mThrowAtBatter;    // 0x30 the user asked for a pitch at the batter
        int mUnk34;            // 0x34 1 while the user picks how the defense stands
        int mDeliveryReady;   // 0x38 set by event 0x3D
        int mPitchCount;      // 0x3C number of offered pitch codes
        int mPitches[5];      // 0x40 offered pitch codes

        // Clears the input and the pitches on offer.
        void Clear()
        {
            Reset();
            mPitchCount = 0;
            // Only the first slot is cleared here. The count hides the rest until the list is rebuilt.
            for (int i = 0; i < 5; ++i)
                mPitches[0] = 0;
        }
        // Clears the input before the next pitch is picked.
        void Reset()
        {
            mDeliveryReady = 0;
            mUnk34 = 0;
            mPitchout = 0;
            mUnk20 = 0;
            mPitchSelected = 0;
            mUnk0 = 0;
            mThrowAtBatter = 0;
            mPitch = 0;
            mUnk8 = 0;
            mUnkC = 0;
            mEffectiveness = 0.0f;
            mAccuracy = 0.0f;
            mUnk1C = 0.0f;
            mUnk28 = -1;
        }
    };

    cPitcherAIState* mState;    // 0x04
    cAIManager* mManager;       // 0x08
    DeliveryInput mDelivery;   // 0x0C input and available pitches for the current delivery
    int mPlayUnderWay;          // 0x60 1 from a pickoff throw, a judged pitch, a walk or a ball
                                //      in play to the play's end
    int mUnk64;                    // 0x64 cleared when the countdown is started
    unsigned short mDeliveryCount; // 0x68 advanced by the pitch delivery hook
    char mPad6A[2];                // 0x6A layout not yet read
    float mUnk6C;                  // 0x6C set to -1 on the countdown event
    int mUnk70;                    // 0x70 cleared when the AI is reset
    int mUnk74;                    // 0x74 cleared when the AI is reset
    int mUnk78;                    // 0x78 cleared when the countdown is started
    int mPitchAllowed;             // 0x7C in scene mode 3 the computer chooses no pitch at 0
    int mUnk80;                    // 0x80 set once the pitcher has thrown to a base

    cPitcherAI(cAIManager* manager, cTPScene* scene);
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
    int IsPitchout();
    void SetPlayUnderWay(int value);
    int HasPitcherControl();
    void TakePitcherControl();
    void ReleasePitcherControl();
    COORD2 GetPitchTarget();
    COORD2 GetChosenAim();
    COORD2 GetAim();
    int GetPhase();
    // The controller input for the current delivery.
    DeliveryInput* GetDelivery() { return &mDelivery; }
    cPitchTables* GetPitchTables();
    void UpdateState3();
    void HandleEvent(int event, cGameEvent* payload, int value);
    void ResetPhase();
    void EndHalfInning();
    void OnRosterChange(int side, cPlayer* incoming, cPlayer* outgoing);
    void SetSelectionEffectiveness(float value);
    bool IsBatterTransitionReady();
    int IsIntentionalBall();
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
    void OnBatterChange();
    void StartPitchCountdown();
    void OnPickoffThrow(const cPickoffThrowEvent* event);
    void OnReleasePitch(const COORD3&);
    void NotifyRosterPitchers(int amount, int value, int skipCurrent);
    void OnEvent8017B6C0(int, int);
    void OnBallPutInPlay();
    void RearmPitchCountdown();
    void OnRunnerIncreasesLead();
    COORD3 GetPitchDirection();
    void RollPitchInjury(float speed, int spot);
    void OnMoundVisit();
    void RefreshPitchList();
    void OrderPitchList(int* ordered, const int* pitches);
    void OnSetupPlay();
    float GetAveragePitchSpeed(int side);
    float GetPitchControl(int pitch);
    COORD2 GetPitchBreak(int pitch);
    float GetPitchDelay();
    float GetAccuracy();
    float GetEffectiveness();
    float GetBasePitchScore(int side, int pitch);
    int GetPitchEventWord(int side, int pitch);
    int GetPitch();
    int GetDeliveryPitch(int unused, int index);
    int FindDeliveryPitch(int unused, int value);
    cTPScene* GetScene();
};

// The pitches of both sides' pitchers: how well each is thrown and how often it is chosen.
class cPitchTables {
public:
    // One 0x2C-byte pitch table entry. In progress: the omitted fields are marked below.
    struct PitchEntry {
        int mPitch;             // 0x00 pitch code
        float mMovement;        // 0x04 how much the pitch breaks, 0 to 1
        float mControl;         // 0x08 how well the pitcher places it, 0 to 1
        float mSpeed;           // 0x0C average speed in miles per hour
        float mAngle;           // 0x10 the way it breaks, in degrees
        int mSide;              // 0x14 team index, or 2 before assignment
        int mEventWord;         // 0x18 carried in the pitch-release event
        int mUnk1C;             // 0x1C initialized to -1
        float mBaseScore;       // 0x20 selection score before the side has thrown five pitches
        float mLateScore;       // 0x24 term that gains weight as more pitches are thrown
        int mWeightIndex;       // 0x28 selection weight index

        PitchEntry() { Reset(); }
        PitchEntry(int pitch, float movement, float control, float speed, float angle, float baseScore)
        {
            Reset();
            mPitch = pitch;
            mMovement = movement;
            mControl = control;
            mSpeed = speed;
            mAngle = angle;
            mBaseScore = baseScore;
        }

        // Leaves the pitch unassigned, with default score weights.
        void Reset()
        {
            mWeightIndex = 1;
            mSide = 2;
            mPitch = 0;
            mUnk1C = -1;
            mBaseScore = 0.0f;
            mControl = 0.0f;
            mAngle = 0.0f;
            mSpeed = 0.0f;
            mMovement = 0.0f;
            mLateScore = 1.0f;
        }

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
    cTPScene* mScene;           // 0x3F4

    cPitchTables(cPitcherAIState* state);
    void SetState(cPitcherAIState* state, int side);
    int GetPitchCount(int side);
    int GetGroup1Count(int side) { return mTables[side].mGroup1Count; }
    int GetGroup2Count(int side) { return mTables[side].mGroup2Count; }
    int GetCloseScoreCount(int side) { return mTables[side].mCloseScoreCount; }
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

// Decides whether a pitcher gets hurt, by a pitch that comes back at them or by being tired.
class cPitcherInjuries {
public:
    cTPScene* mScene;           // 0x0

    cPitcherInjuries(cTPScene* scene);
    void Reset();
    void RollPitchInjury(float speed, int spot);
    void CheckPitcherStaminaInjury(float threshold);
};

// The pitcher's state, which cPitcherAI makes and owns (0x73C bytes).
class cPitcherAIState {
public:
    cTPScene* mScene;           // 0x000
    cPitcherAI* mAI;            // 0x004
    // 0x008 how far the next pitch has come: 0 everyone gets into place, 1 it is chosen and aimed,
    // 2 the windup, 3 the ball has been thrown, 4 the batter is walked on purpose.
    int mPhase;
    int mPitch;                 // 0x00C the chosen pitch, or 0
    float mEffectiveness;       // 0x010 the pitch's effectiveness
    float mAccuracy;            // 0x014 the pitch's accuracy; signed, and readers use its size
    int mHasControl;            // 0x018 the pitcher does the pitching, and the fielders leave them alone
    int mHasReleased;           // 0x01C the ball has left the hand
    COORD2 mChosenAim;          // 0x020 where the user or the CPU aims
    COORD2 mTarget;             // 0x028 where the pitch goes
    COORD2 mAim;                // 0x030 mChosenAim copied in; the pitch checks compare it with mTarget
    cPitchTables mPitchTables;  // 0x038
    int mPitchout;              // 0x430 this pitch is a pitchout
    int mThrowAtBatter;         // 0x434 this pitch is thrown at the batter
    cCountdown mCountdown;      // 0x438
    cPitcherAICPU mCPU;         // 0x440
    cPitcherInjuries mInjuries; // 0x734
    cPitcherTunables* mTunables; // 0x738 the record named "pitcher"

    cPitcherAIState(cPitcherAI* ai, cTPScene* scene);
    void Clear();
    void Reset();
    void SetPhase(int phase);
    cBallActor* GetBall();
    bool HasReleasedPitch();
    void InitiatePitch();
    int UpdatePitchSelection();
    void PrepareDelivery();
    cPlayerAction* CreateWindupActions();
    bool ReactsToStealOfHome();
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
    bool GetMistakeOffset(cPitchTables::PitchEntry* entry, COORD2* offset);
    bool ThrowMistake(cPitchTables::PitchEntry* entry, COORD2* target);
    void MissTarget(cPitchTables::PitchEntry* entry);
    void ReleasePitch(const COORD3& position);
    void ChooseHittableTarget(COORD2* target);
    bool IsPitcherReady();
    void TirePitcher();
    void BuildDefaultPitchRepertoire(cPlayer* pitcher);
    // Keeps the delivery override with the CPU's other selection state.
    void SetSelectionEffectiveness(float value) { mCPU.SetSelectionEffectiveness(value); }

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

#endif
