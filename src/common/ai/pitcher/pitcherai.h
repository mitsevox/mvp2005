// pitcherai.h: cPitcherAI, the pitcher's AI. The class name is ours, read from EA's file name
// pitcherai.cpp (its asserts' __FILE__); this header's own path is not in the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef PITCHERAI_H
#define PITCHERAI_H

#include "gamelib/gamelib.h"
#include "common/ai/batter/batterai.h"
#include "common/animation/sceneobject.h"

class cScene;
class cAIManager;
class cPitcherAI;
class cPitcherAIState;
class cPitcherTunables;

// In progress: the classes below are named for where they sit until what they hold is read.

// One of the 11 entries of cPitcherAIUnkList (0x34 bytes, vtable 0x80660E48).
class cPitcherAIUnkEntry {
public:
    char mPad0[0x30];       // 0x00 layout not yet read

    virtual ~cPitcherAIUnkEntry() {}
};

// Part of cPitcherAIUnk440 (0x2D8 bytes, vtable 0x80660E30): 11 entries after 0x94 bytes not
// yet read.
class cPitcherAIUnkList {
public:
    char mPad0[0x94];                   // 0x000 layout not yet read
    cPitcherAIUnkEntry mEntries[11];    // 0x094
    int mUnk2D0;                        // 0x2D0

    virtual ~cPitcherAIUnkList() {}
};

// A member of cPitcherAIState at 0x440 (0x2F4 bytes, vtable 0x80660E00); its constructor is
// fn_802376A0.
class cPitcherAIUnk440 {
public:
    int mUnk0;                  // 0x000
    cPitcherAIUnkList mList;    // 0x004
    char mPad2DC[0x14];         // 0x2DC layout not yet read

    cPitcherAIUnk440(cPitcherAIState* state, cPitcherAI* ai, cScene* scene);
    virtual ~cPitcherAIUnk440() {}
};

// The pitcher's state, which cPitcherAI makes and owns (0x73C bytes).
class cPitcherAIState {
public:
    cScene* mScene;             // 0x000
    cPitcherAI* mAI;            // 0x004
    int mUnk8;                  // 0x008 0 on reset; other pitcherai.cpp code sets it
    int mUnkC;                  // 0x00C
    float mUnk10;               // 0x010
    float mUnk14;               // 0x014
    int mUnk18;                 // 0x018 0 on reset
    int mUnk1C;                 // 0x01C
    COORD2 mUnk20;              // 0x020
    COORD2 mUnk28;              // 0x028
    COORD2 mUnk30;              // 0x030
    char mPad38[0x3F4];         // 0x038 a member built by fn_8022FF2C, not yet read
    char mPad42C[4];            // 0x42C not yet read
    int mUnk430;                // 0x430
    int mUnk434;                // 0x434
    char mPad438[8];            // 0x438 a countdown, not yet declared
    cPitcherAIUnk440 mUnk440;   // 0x440
    char mPad734[4];            // 0x734 a member built by fn_802361C0, not yet read
    cPitcherTunables* mTunables; // 0x738 the record named "pitcher"

    cPitcherAIState(cPitcherAI* ai, cScene* scene);
    void Clear();
    void Reset();
    void SetUnk8(int value);
};

// The pitcher's AI, made by the AI manager (0x84 bytes, vtable 0x80660D80). It keeps the
// pitcher's state in mState.
class cPitcherAI : public cAIBase {
public:
    cPitcherAIState* mState;    // 0x04
    cAIManager* mManager;       // 0x08
    char mPadC[0x54];           // 0x0C layout not yet read
    int mUnk60;                 // 0x60 0 on reset; other pitcherai.cpp code sets it to 0 or 1
    char mPad64[0x20];          // 0x64 layout not yet read

    cPitcherAI(cAIManager* manager, cScene* scene);
    virtual void Update();
    virtual ~cPitcherAI();

    void Reset();
    void Restart();
    bool UseStretch();
    COORD2 GetUnk28();
    int GetUnk430();
    void SetUnk60(int value);
};

#endif
