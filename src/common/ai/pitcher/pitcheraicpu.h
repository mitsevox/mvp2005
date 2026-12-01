// pitcheraicpu.h: the pitcher's tuning record. The folder is pitcheraicpu.cpp's (EA's path string);
// this header's own path is not in the binary. The class and member names are EA's: the type id
// and the names its Register lists. Which of pitcherai.cpp and pitcheraicpu.cpp holds the class
// is not settled (evidence.tsv).
#ifndef PITCHERAICPU_H
#define PITCHERAICPU_H

#include "gamelib/tunables.h"
#include "common/spline.h"

// Pitcher tuning, filed under "ptu": BestPitches and WorstPitches (0 to 300, defaults 135 and
// 30), a LowEnergyInjury value (0 to 1), two curves (pitch effectiveness against difficulty,
// CPU pitch bias against rating), and, for each pairing of CPU or user pitcher (first letter)
// with CPU or user batter (second letter), one value per situation: the same or a new batter,
// with or without runners, and a runner taking a bigger lead.
class cPitcherTunables : public cTunables {
public:
    cSpline Pitch_Effectiveness_Spline; // 0x4 effectiveness against difficulty
    cSpline CPUPitch_PitchBias;         // 0x10 bias against rating
    float BestPitches;                  // 0x1C default 135
    float WorstPitches;                 // 0x20 default 30
    float LowEnergyInjury;              // 0x24
    float CCSameBatter_NoRunners;       // 0x28
    float CCSameBatter_WithRunners;     // 0x2C
    float CCNewBatter_NoRunners;        // 0x30
    float CCNewBatter_WithRunners;      // 0x34
    float CUSameBatter_NoRunners;       // 0x38
    float CUSameBatter_WithRunners;     // 0x3C
    float CUNewBatter_NoRunners;        // 0x40
    float CUNewBatter_WithRunners;      // 0x44
    float UCSameBatter_NoRunners;       // 0x48
    float UCSameBatter_WithRunners;     // 0x4C
    float UCNewBatter_NoRunners;        // 0x50
    float UCNewBatter_WithRunners;      // 0x54
    float UUSameBatter_NoRunners;       // 0x58
    float UUSameBatter_WithRunners;     // 0x5C
    float UUNewBatter_NoRunners;        // 0x60
    float UUNewBatter_WithRunners;      // 0x64
    float CCRunnerIncreasesLead;        // 0x68
    float CURunnerIncreasesLead;        // 0x6C
    float UCRunnerIncreasesLead;        // 0x70
    float UURunnerIncreasesLead;        // 0x74

    cPitcherTunables();
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return 0x1011A855; }
    virtual cTunables* Create();
    virtual void Slot8();

    // The record the game's pitchers use (the one named "pitcher").
    static cPitcherTunables* Get();

    static const char* sClassName;
};

#endif
