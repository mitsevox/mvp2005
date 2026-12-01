// runneraiprivate.h: the runner AI's private side. The folder is runneraiprivate.cpp's (EA's path
// string); this header's own path is not in the binary.
// In progress: only what the matched functions use is declared.
#ifndef RUNNERAIPRIVATE_H
#define RUNNERAIPRIVATE_H

#include "common/ai/runner/runattrib.h"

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
    void AddMove(cPlayer* runner, int range);
    void AddFielderPlay(cPlayer* runner);
    void AddByMove(cPlayer* runner);
};

// The base each runner is heading to, taken once early in a play and kept for three seconds after
// Start; lives at +0x9C of the runner AI's private object. Runners are indexed 0..3 like
// cRunAttrib's; bases are 0 first, 1 second, 2 third, 3 home.
class cBaseSnapshot {
public:
    float mStartTime;            // 0x00 seconds of the scene's frame count at Start; -1 before
    int mBase[4];                // 0x04 each runner's next base when taken; -1 for none
    cScene* mScene;              // 0x14 the scene whose frame count times the window
    cRunnerAIPrivate* mOwner;    // 0x18 the runner AI's private object holding this snapshot
    int mTaken;                  // 0x1C nonzero once the bases are taken

    cBaseSnapshot(cScene* scene, cRunnerAIPrivate* owner);
    void Reset();
    void Start();
    bool IsValid();
    void Clear();
    int GetBase(cPlayer* runner);
};

// The runner AI's private object (0x548 bytes, built by fn_8025CDFC, its vtable 0x806617E8 holds
// only the destructor fn_8025CF04). In progress: only the members matched code reads or builds
// are declared.
class cRunnerAIPrivate {
public:
    char mPad000[0x4];             // 0x000 layout unknown
    cInjuryChecks mInjuries;       // 0x004
    char mPad048[0x54];            // 0x048 a sub-object, not written yet
    cBaseSnapshot mBases;          // 0x09C
    char mPad0BC[0x130];           // 0x0BC sub-objects, not written yet
    cScene* mScene;                // 0x1EC the scene the runners play in
    char mPad1F0[0x278];           // 0x1F0 layout unknown
    cRunAttrib mRunAttrib;         // 0x468
    char mPad4BC[0x88];            // 0x4BC layout unknown

    virtual ~cRunnerAIPrivate();

    cPlayer* GetPlayer(int slot);
    cPlayer* GetRunnerAhead(int slot);
    cPlayer* GetRunnerBehind(int slot);
};

#endif
