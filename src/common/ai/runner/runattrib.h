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
// In progress: the team code (ai_all) owns this class; until it declares it, only the member the
// matched runner code reads is declared here.
class cTeam {
public:
    char mPad00[0x4C];          // unknown: 0x00..0x4B, not read by matched runner code
    unsigned int mFrameCount;   // 0x4C frames counted at 60 Hz
};

// A player on the field. In progress: the player code declares this class; until it does, only
// the members the matched runner code reads are declared here.
class cPlayer {
public:
    char mPad000[0x458];  // unknown: 0x000..0x457, not read by matched runner code
    int mSlot;            // 0x458 field slot: 9 is the batter-runner, 10..12 the runners on base
    char mPad45C[0x158];  // unknown: 0x45C..0x5B3, not read by matched runner code
    int mUnk5B4;          // 0x5B4 an id runner and animation code set; 11..16 queue injury rolls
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
