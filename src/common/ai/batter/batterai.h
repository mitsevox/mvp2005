// batterai.h: cBatterAI, the batter's AI: how and when the batter swings. The class name is ours,
// read from EA's file name batterai.cpp (its asserts' __FILE__); this header's own path is not in
// the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef BATTERAI_H
#define BATTERAI_H

#include "common/ai/batter/batteraicpu.h"

class cScene;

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
    char mPad4[0x200];      // 0x004 the AI manager (0x004) and members built by the constructor
    cScene* mScene;         // 0x204
    int mState;             // 0x208 Init sets 10
    cBatterAICPU mCPU;      // 0x20C
    char mPad28C[0x58];     // 0x28C members built by the constructor, layout not yet read

    virtual void Update();
    virtual ~cBatterAI();

    void Reset();
    void Init();
    void SetState(int state);
};

#endif
