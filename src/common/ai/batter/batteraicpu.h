// batteraicpu.h: cBatterAICPU, the computer-controlled half of the batter AI, and cBatterTunable,
// the batter's tuning record, whose code follows cBatterAICPU's in the object. cBatterAICPU's
// name is ours, read from EA's file name batteraicpu.cpp (its asserts' __FILE__); this header's
// own path is not in the binary.
#ifndef BATTERAICPU_H
#define BATTERAICPU_H

#include "gamelib/tunables.h"
#include "common/spline.h"

class cBatterAI;
class cScene;
class cAIManager;

// A member of cBatterAICPU at 0x44 (0x28 bytes, up to the member at 0x6C): ints and floats, all
// cleared to 0 by its constructor and by Clear. In progress: the name is ours; what it holds is not
// yet read.
struct cBatterAICPUUnk44 {
    int mUnk0;      // 0x00
    float mUnk4;    // 0x04
    int mUnk8;      // 0x08
    float mUnkC;    // 0x0C
    float mUnk10;   // 0x10
    int mUnk14;     // 0x14
    int mUnk18;     // 0x18
    int mUnk1C;     // 0x1C
    int mUnk20;     // 0x20
    float mUnk24;   // 0x24

    cBatterAICPUUnk44() {
        Clear();
    }
    void Clear() {
        mUnk0 = 0;
        mUnk4 = 0.0f;
        mUnk8 = 0;
        mUnkC = 0.0f;
        mUnk10 = 0.0f;
        mUnk14 = 0;
        mUnk18 = 0;
        mUnk1C = 0;
        mUnk20 = 0;
        mUnk24 = 0.0f;
    }
};

// A member of cBatterAICPU at 0x6C (0x10 bytes, to the end at 0x7C): two pairs of floats, set
// together by Unk801D7084, blended by Unk801D7030 and read from the first pair by Unk801D7078; its
// constructor sets both entries to 88. In progress: the name is ours; what the floats mean is not
// yet read.
struct cBatterAICPUUnk6C {
    float mUnk0[2];     // 0x00
    float mUnk8[2];     // 0x08

    cBatterAICPUUnk6C();
    void Unk801D7030(int i, float value);
    float Unk801D7078(int i);
    void Unk801D7084(int i, float value);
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
    cScene* mScene;     // 0x30
    cAIManager* mUnk34; // 0x34 the scene's mUnk700
    int mUnk38;         // 0x38 Unk801D5C1C and Unk801D5C7C clear it
    int mUnk3C;         // 0x3C Unk801D5CF0 clears it
    int mUnk40;         // 0x40 Unk801D5CF0 clears it
    cBatterAICPUUnk44 mUnk44; // 0x44
    cBatterAICPUUnk6C mUnk6C; // 0x6C

    cBatterAICPU();
    void Unk801D03FC(cBatterAI* batterAI, cScene* scene);
    void Unk801D043C();
    int Unk801D0C30();
    void DrawSwingForWidePitch();
    bool HasEmptyBasesStrategyFlag();
    int SelectSwingAction(int* action, int* strategySwing, int* timingFlag);
    int Unk801D5914(int a, int flag);
    int Unk801D5974();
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
    void Unk801D5D00();     // not yet read
    void Unk801D6108();
    void MaybeDelayNextSwing(int running, int value);
    int IsPitchAccuracyLow();
    bool IsPitchTargetNearCenter();
    void CheckPitchFlightTime();
    void Unk801D04C0();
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

    // The record named by sNameHash.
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
    // HashString of the record's name, which Get finds it by.
    static unsigned int sNameHash;
};

#endif
