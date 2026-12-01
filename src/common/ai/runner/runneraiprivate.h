// runneraiprivate.h: the runner AI's private side. The folder is runneraiprivate.cpp's (EA's path
// string); this header's own path is not in the binary.
// In progress: only what the matched functions use is declared.
#ifndef RUNNERAIPRIVATE_H
#define RUNNERAIPRIVATE_H

#include "common/ai/runner/runattrib.h"

// The runner AI's private object (0x548 bytes, built by fn_8025CDFC). Its layout is not read by
// any matched function yet.
class cRunnerAIPrivate;

// The runners queued during a play for an injury roll, in four lists by what queued them; lives at
// +0x4 of the runner AI's private object. Each list is indexed by slot - 9 and holds the player or
// 0. The roll over all four lists (0x8026647C) is not written in C++ yet.
class cInjuryChecks {
public:
    cPlayer* mPastNextBase[4];  // 0x00 runners heading past their next base; rolled only when
                                //      mPhase is 6
    cPlayer* mMoveHigh[4];      // 0x10 runners whose mUnk5B4 was 14..16
    cPlayer* mFielderPlay[4];   // 0x20 runners the fielder code queued through the runner AI
    cPlayer* mMoveLow[4];       // 0x30 runners whose mUnk5B4 was 11..13
    int mPhase;                 // 0x40 the phase the runner AI last passed in; 6 after Clear

    cInjuryChecks();
    void Reset();
    void Clear();
    void SetPhase(int phase);
    void AddPastNextBase(cPlayer* runner);
    void AddMove(cPlayer* runner, int high);
    void AddFielderPlay(cPlayer* runner);
    void AddByMove(cPlayer* runner);
};

// The base each runner is heading to, taken once early in a play and kept for three seconds after
// Start; lives at +0x9C of the runner AI's private object. Runners are indexed 0..3 like
// cRunAttrib's; bases are 0 first, 1 second, 2 third, 3 home.
class cBaseSnapshot {
public:
    float mStartTime;            // 0x00 seconds on the team's frame count when Start ran; -1 before
    int mBase[4];                // 0x04 each runner's next base when taken; -1 for none
    cTeam* mTeam;                // 0x14 the team whose frame count times the window
    cRunnerAIPrivate* mOwner;    // 0x18 the runner AI's private object holding this snapshot
    int mTaken;                  // 0x1C nonzero once the bases are taken

    cBaseSnapshot(cTeam* team, cRunnerAIPrivate* owner);
    void Reset();
    void Start();
    bool IsValid();
    void Clear();
    int GetBase(cPlayer* runner);
};

#endif
