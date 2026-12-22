// pitcheraicpu.h: the pitcher's tuning record. The folder is pitcheraicpu.cpp's (EA's path string);
// this header's own path is not in the binary. The class and member names are EA's: the type id
// and the names its Register lists. Which of pitcherai.cpp and pitcheraicpu.cpp holds the class
// is not settled (evidence.tsv).
#ifndef PITCHERAICPU_H
#define PITCHERAICPU_H

#include "gamelib/tunables.h"
#include "common/spline.h"

// Reads a curve at one point.
extern "C" float fn_8033CDC4(cSpline* curve, float argument);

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
    // Seconds before the CPU's next pitch by pairing (CPU-CPU, CPU-user, user-CPU, user-user),
    // then by situation: same batter without and with runners, new batter without and with them.
    float Delays[4][4];                 // 0x28
    float RunnerIncreasesLead[4];       // 0x68 CPU-CPU, CPU-user, user-CPU, user-user

    cPitcherTunables();
    float GetPitchBias(float score) { return fn_8033CDC4(&CPUPitch_PitchBias, score); }
    // The stamina a pitch takes from the arm that lasts longest and from the one that tires first.
    float GetLeastPitchCost() { return 100.0f / BestPitches; }
    float GetMostPitchCost() { return 36.0f / WorstPitches; }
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
