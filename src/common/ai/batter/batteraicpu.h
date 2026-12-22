// batteraicpu.h: cBatterAICPU, the computer-controlled half of the batter AI, and cBatterTunable,
// the batter's tuning record, whose code follows cBatterAICPU's in the object. cBatterAICPU's
// name is ours, read from EA's file name batteraicpu.cpp (its asserts' __FILE__); this header's
// own path is not in the binary.
#ifndef BATTERAICPU_H
#define BATTERAICPU_H

#include "gamelib/tunables.h"
#include "common/spline.h"
#include "realcore/realmath.h"

class cBatterAI;
class cTPScene;
class cAIManager;

// What the CPU batter has made up its mind to do about a pitch, cBatterAICPU's member at 0x44.
// The names are ours.
struct cBatterSwingPlan {
    int mSwings;    // 0x00 1 to swing, or bunt
    float mTiming;  // 0x04 when the swing starts, as GetSwingTimingOffset counts it
    int mTimed;     // 0x08 1 when the swing is on time
    float mLeftRight; // 0x0C where the swing is aimed, from -1 to 1 each way
    float mUpDown;  // 0x10
    int mUnk14;     // 0x14
    int mUnk18;     // 0x18
    int mUnk1C;     // 0x1C
    int mChargesMound;     // 0x20 1 to go for the pitcher who hit him
    float mChargeMoundTime; // 0x24 when, in seconds of the scene's time

    cBatterSwingPlan() {
        Clear();
    }
    void Clear() {
        mSwings = 0;
        mTiming = 0.0f;
        mTimed = 0;
        mLeftRight = 0.0f;
        mUpDown = 0.0f;
        mUnk14 = 0;
        mUnk18 = 0;
        mUnk1C = 0;
        mChargesMound = 0;
        mChargeMoundTime = 0.0f;
    }
};

// The pitch speed, in miles per hour, the CPU batter expects of each side's pitcher; the last
// member of cBatterAICPU. The name is ours.
struct cExpectedPitchSpeed {
    float mExpected[2]; // 0x00 by side
    float mLast[2];     // 0x08 the last pitch's speed, by side

    cExpectedPitchSpeed();
    void AddPitch(float speed, int side);
    float GetSpeed(int side);
    void SetSpeed(float speed, int side);
};

// The pitch type and target displacement remembered for one previous pitch.
struct cBatterPitchSample {
    int mPitchType;
    float mTargetDisplacement;
};

// The CPU batter's decisions for one cBatterAI, which holds it at 0x20C (0x7C bytes, up to
// cBatterAI's own member at 0x288). Its functions are the ones that follow batterai.cpp in the
// object.
class cBatterAICPU {
public:
    cBatterPitchSample mPitchHistory[5]; // 0x00 oldest pitch first
    int mUnk28;         // 0x28 count of retained pitches
    cBatterAI* mBatterAI; // 0x2C the batter AI that holds this one
    cTPScene* mScene;   // 0x30
    cAIManager* mUnk34; // 0x34 the scene's mUnk700
    int mUnk38;         // 0x38 Unk801D5C1C and Unk801D5C7C clear it
    int mUnk3C;         // 0x3C Unk801D5CF0 clears it
    int mUnk40;         // 0x40 Unk801D5CF0 clears it
    cBatterSwingPlan mPlan; // 0x44 the swing at the pitch in flight
    cExpectedPitchSpeed mExpectedSpeed; // 0x6C

    cBatterAICPU();
    void Unk801D03FC(cBatterAI* batterAI, cTPScene* scene);
    void Unk801D043C();
    int GetOtherSceneDifficulty();
    int GetPitchingSideDifficulty();
    int HasObviousRepeatPitch();
    float GetZoneScore(const COORD2& point);
    float GetPitchWeakness();
    void OnPitchReleased(const COORD3& position);
    int Unk801D0C30();
    void DrawSwingForWidePitch();
    bool HasEmptyBasesStrategyFlag();
    int SelectSwingAction(int* action, int* strategySwing, int* timingFlag);
    int Unk801D5914(int a, int flag);
    int IsTimeToChargeMound();
    bool CanUseSwingDecision();
    void Unk801D5A50(float* a, float* b);
    void Unk801D5C1C();
    void Unk801D5C5C();
    void Unk801D5C7C();
    void Unk801D5CDC(int* a, int* b);
    void Unk801D5CF0();
    void Unk801D5F2C();
    void Unk801D63A8();
    void Unk801D67CC();
    void SetSwingTimingWithStrongAdjustment(int positive);
    void SetSwingTimingWithReducedAdjustment(int positive);
    void SetSwingTimingWithRandomAdjustment();
    void SetSwingTimingWithSmallRandomAdjustment();
    void SetSwingTimingWithRandomFactors();
    float RecordPitchAndGetMixAdjustment(int pitchType, float targetDisplacement);
    void DrawSignedSwingFactors();
    void Unk801D34E4();
    void Update();
    void Unk801D5CBC();
    void GuessPitchSide();
    void ResetExpectedPitchSpeed();
    void DecideToChargeMound(int hitByPitch, int intentional);
    float GetSwingChance(const COORD2& point);
    bool DecideToSwing();
    bool DecideToSwingAtMissedPitch();
    int DecideSwing();
    bool DecideToBuntForHit();
    bool DecideToSacrifice();
    void ChooseSwingAim();
    void AimAtRepeatPitch();
    void AimAtMissedPitch();
    void AimSwing();
    void AimSacrifice();
    float DrawAimAccuracy();
    float GetTimingChanceForTarget();
    float DrawTimingAccuracy();
    void TimeShowdownSwing();
    void TimeSwing();
    void TimeSwingAtRepeatPitch();
    void TimeSwingAtMissedPitch();
    void ChooseSwingTiming();
    float Unk801D18B4();
    float GetZoneSwingChance(const COORD2& point);
    float GetChaseChance(const COORD2& point);
    float GetCountChaseChance(const COORD2& point);
    float GetCountZoneSwingChance(const COORD2& point);
    void ReadPitch(COORD2* target, COORD2* expected);
    int IsPitchAccuracyLow();
    bool IsPitchTargetNearCenter();
    void CheckPitchFlightTime();
    void PlanSwing();
    void ScorePitchForTiming(float* primary, float* secondary);
    void CheckUnkTiming(float primary, float secondary);
    void ChooseSwingTimingAdjustment(float primary, float secondary);
    void SelectUnkTiming();
};

// Changes the outcome of the two-input CPU timing check.
extern float lbl_8061CBE0;
extern float lbl_8061CBDC;
extern float lbl_8061CBE4;
extern float lbl_8061CBE8;
extern float lbl_8061CBEC;
extern float lbl_8061CBF0;
extern float lbl_8061CBF4;

// One named weight in cBatterTunable. A weight with no name is unused.
struct cBatterWeight {
    float mWeight;      // 0x00
    char mName[20];     // 0x04 the name it is registered under

    cBatterWeight() {
        mWeight = 0.0f;
        mName[0] = 0;
    }
};

// One named factor in cBatterTunable with the range it may be scaled by.
struct cBatterFactor {
    float mWeight;      // 0x00
    float mMinMod;      // 0x04
    float mMaxMod;      // 0x08
    char mName[20];     // 0x0C the name it and its range are registered under

    cBatterFactor() {
        mWeight = 0.0f;
        mMinMod = 0.0f;
        mMaxMod = 0.0f;
        mName[0] = 0;
    }
};

// The batter's tuning, filed under "bth": what decides the contact quality of a swing and the
// speed and angle the ball leaves the bat at. Its groups are named after the members below.
class cBatterTunable : public cTunables {
public:
    cBatterWeight BallDesiredUpDownAngleWeights[2];   // 0x004 PitchLoc, PitchType
    cBatterFactor OutgoingBallSpeedWeights[4];        // 0x034 BatterPower, ContactQuality_,
                                                      //       AmountOfPull, PitchSpeed
    cBatterFactor ContactQualityFactors[6];           // 0x0B4 Timing, HotColdZone,
                                                      //       ContactAttr4Pitch, LRIntent,
                                                      //       UDvsPitchType, UDvsPitchLoc
    cBatterWeight PitchAttribs[3];                    // 0x174 PEffect, PAccuracy, PAttribs4Pitch;
                                                      //       named but not registered
    cSpline LRInfluence;                              // 0x1BC LRIntent -> contact quality
    cSpline TimingInfluence;                          // 0x1C8 timing -> contact quality
    cSpline ContQualInfluence;                        // 0x1D4 contact quality -> ball speed

    cBatterTunable();
    virtual ~cBatterTunable() {}
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return 0xC12D4655; }
    virtual cTunables* Create();
    virtual void Slot8();

    // The batter's record.
    static cBatterTunable* Get();

    float ContactQualityWeight(int i);
    float ContactQualityMinMod(int i);
    float ContactQualityMaxMod(int i);
    float ContactQualityTotal();
    float UpDownAngleWeight(int i);
    float UpDownAngleTotal();
    float BallSpeedWeight(int i);
    float BallSpeedMinMod(int i);
    float BallSpeedMaxMod(int i);
    float BallSpeedTotal();

    static const char* sClassName;
};

#endif
