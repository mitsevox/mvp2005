// runattrib.h: cRunAttrib, the random timing each baserunner rolls for a play. The folder is
// runattrib.cpp's (EA's path string); this header's own path is not in the binary.
#ifndef RUNATTRIB_H
#define RUNATTRIB_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

// The larger of a and b. Declared here until a general game-side header exists.
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// Frames since the last update (1 at 60 Hz); timers count down by gFrameStep / 60 seconds.
// Read across the game code; declared here until its owner is known.
extern int gFrameStep;

// Per-runner random values rolled at the start of a play: how long each runner waits, and four
// values per runner. Runners are indexed 0..3 by RunnerIndex.
class cRunAttrib {
public:
    float mDelay[4];         // 0x00 seconds each runner still waits, counted down by Update
    float mVariation[4][4];  // 0x10 four rolled values per runner
    cScene* mScene;          // 0x50 the scene whose runners the values were rolled for

    cRunAttrib();
    ~cRunAttrib();
    void Reset();
    float GetValue(int kind, cPlayer* runner, int index);
    int PickIndex(float roll, const float* weights, int count);
    float GetVariation(cPlayer* runner, int index);
    float RollValue(cPlayer* runner);
    void RollVariations(float base);
    bool AnyDelayLeft();
    void RollDelays(float base);
    int RunnerIndex(cPlayer* runner);
    void RollLate(cScene* scene);
    void Roll(cScene* scene);
    void Update();
    float GetDelay(cPlayer* runner);
};

#endif
