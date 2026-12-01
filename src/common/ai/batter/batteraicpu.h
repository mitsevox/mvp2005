// batteraicpu.h: cBatterAICPU, the computer-controlled half of the batter AI, and cBatterTunable,
// the batter's tuning record, whose code follows cBatterAICPU's in the object. cBatterAICPU's
// name is ours, read from EA's file name batteraicpu.cpp (its asserts' __FILE__); this header's
// own path is not in the binary.
#ifndef BATTERAICPU_H
#define BATTERAICPU_H

#include "gamelib/tunables.h"
#include "common/spline.h"

// The CPU batter's decisions for one cBatterAI, which holds it at 0x20C (0x7C bytes, up to
// cBatterAI's own member at 0x288). Its functions are the ones that follow batterai.cpp in the
// object.
class cBatterAICPU {
public:
    char mPad0[0x7C];   // 0x00 layout unknown

    void Update();
    // Unread; named for their caller: cBatterAI::OnEvent8017B4F8 calls Unk801D5CBC.
    void Unk801D5CBC();
    void Unk801D6108();
};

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
