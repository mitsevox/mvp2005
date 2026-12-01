// batterai.h: cBatterAI, the batter's AI: how and when the batter swings. The class name is ours,
// read from EA's file name batterai.cpp (its asserts' __FILE__); this header's own path is not in
// the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef BATTERAI_H
#define BATTERAI_H

#include "common/ai/batter/batteraicpu.h"

class cScene;

// Two ints cBatterAI holds at 0x28C. In progress: the name is ours; what they hold is not yet
// read.
struct cBatterAIUnkPair {
    int mA;     // 0x0
    int mB;     // 0x4

    void Set(int a, int b) {
        mA = a;
        mB = b;
    }
    void SetB(int b) {
        mB = b;
    }
};

// A member of cBatterAI at 0xE0 (0x40 bytes): its constructor (fn_801D7FC0) stores the scene, and
// Unk801D7FD8 sets its words to 6, 0 and -1. In progress: the name is ours; what it holds is not
// yet read.
class cBatterAIUnkE0 {
public:
    char mPad0[0x40];   // 0x00 layout unknown

    void Unk801D7FCC();
    void Unk801D7FD8();
    void Unk801D801C(int value);
};

// The base every role's AI derives from: one pure virtual (its vtable at 0x80660620, built by
// fn_8035AB00). Shared by the batter, fielder, pitcher, runner and ai_all objects.
// In progress: its name is ours and its own data, if any, is unknown.
class cAIBase {
public:
    virtual void Update() = 0;
};

// The batter's AI, made by the AI manager (0x2E4 bytes, vtable 0x806606E0). It runs the CPU
// batter through mCPU and reads the game's situation from mScene.
class cBatterAI : public cAIBase {
public:
    char mPad4[0xDC];       // 0x004 the AI manager (0x004) and members built by the constructor
    cBatterAIUnkE0 mUnkE0;  // 0x0E0
    char mPad120[4];        // 0x120 a member built by fn_8035B200, layout not yet read
    int mUnk124;            // 0x124 compared with 2
    char mPad128[0xDC];     // 0x128 layout not yet read
    cScene* mScene;         // 0x204
    int mState;             // 0x208 Init sets 10
    cBatterAICPU mCPU;      // 0x20C
    int mUnk288;            // 0x288 a code the state machine (fn_801C4530) acts on in state 4
    cBatterAIUnkPair mUnk28C; // 0x28C
    float mWaitUntil;       // 0x294 the scene time, in seconds, state 7 waits for; 0 for none
    char mPad298[0x4C];     // 0x298 layout not yet read

    virtual void Update();
    virtual ~cBatterAI();

    void Reset();
    void Init();
    // The AI manager's events, named for the manager function that sends them until the moment
    // each marks is known.
    void OnEvent8017AFA0();
    void OnEvent8017B4A0(int unused);
    void OnEvent8017B4F8();
    void OnEvent8017B5F4(int flag);
    void OnEvent8017B658(int value);
    void OnEvent8017B83C(int unused);
    void SetState(int state);
    bool StartWait(float seconds);
    bool IsBatterKind();
    void Unk801CF1BC();
};

#endif
