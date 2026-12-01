// runattrib.h: cRunAttrib, the random timing each baserunner rolls for a play. The folder is
// runattrib.cpp's (EA's path string); this header's own path is not in the binary.
#ifndef RUNATTRIB_H
#define RUNATTRIB_H

// The larger of a and b. Declared here until a general game-side header exists.
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// Frames since the last update (1 at 60 Hz); timers count down by gFrameStep / 60 seconds.
// Read across the game code; declared here until its owner is known.
extern int gFrameStep;

// The team a runner plays for (it holds the players by field slot and the random generator).
// Its layout is not read by any matched function yet.
class cTeam;

// A player on the field. In progress: the player code declares this class; until it does, only
// the member the matched runner code reads is declared here.
class cPlayer {
public:
    char mPad000[0x458];  // unknown: 0x000..0x457, not read by matched runner code
    int mSlot;            // 0x458 field slot: 9 is the batter-runner, 10..12 the runners on base
};

// Per-runner random values rolled at the start of a play: how long each runner waits, and four
// values per runner. Runners are indexed 0..3 by RunnerIndex.
class cRunAttrib {
public:
    float mDelay[4];         // 0x00 seconds each runner still waits, counted down by Update
    float mVariation[4][4];  // 0x10 four rolled values per runner
    cTeam* mTeam;            // 0x50 the batting team the values were rolled for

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
    void RollLate(cTeam* team);
    void Roll(cTeam* team);
    void Update();
    float GetDelay(cPlayer* runner);
};

#endif
