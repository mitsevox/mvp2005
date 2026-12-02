// pitcherai.h: cPitcherAI, the pitcher's AI. The class name is ours, read from EA's file name
// pitcherai.cpp (its asserts' __FILE__); this header's own path is not in the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef PITCHERAI_H
#define PITCHERAI_H

#include "gamelib/gamelib.h"
#include "common/ai/batter/batterai.h"
#include "common/animation/sceneobject.h"
#include "common/ai/general/countdown.h"

class cScene;
class cAIManager;
class cPitcherAI;
class cPitcherAIState;
class cPitcherAIUnk440;
class cPitcherTunables;
class cBallActor;

// The debug menu's "Override Pitch Accuracy" setting, and its "Pitch Accuracy", which replaces
// the pitch's accuracy while the setting is on.
extern int gOverridePitchAccuracy;
extern float gPitchAccuracy;

// The same pair for the pitch's effectiveness: "Override Pitch Effectiveness" and "Pitch
// Effectiveness".
extern int gOverridePitchEffectiveness;
extern float gPitchEffectiveness;

// In progress: the classes below are named for where they sit until what they hold is read.

// One of the 11 entries of cPitcherAIUnkList (0x34 bytes, vtable 0x80660E48).
class cPitcherAIUnkEntry {
public:
    char mPad0[0x30];       // 0x00 layout not yet read

    cPitcherAIUnkEntry() {}
    virtual ~cPitcherAIUnkEntry() {}
    void FinishSetup();
};

// Part of cPitcherAIUnk440 (0x2D8 bytes, vtable 0x80660E30): index arrays and list state,
// then 11 entries at +0x94.
class cPitcherAIUnkList {
public:
    int mUnk0[11];                      // 0x000 reset to -1
    int mUnk2C[11];                     // 0x02C reset to -1
    int mUnk58[11];                     // 0x058 reset to -1
    int mUnk84;                         // 0x084
    int mUnk88;                         // 0x088
    int mUnk8C;                         // 0x08C
    cScene* mScene;                     // 0x090
    cPitcherAIUnkEntry mEntries[11];    // 0x094
    cPitcherAIUnk440* mOwner;           // 0x2D0

    cPitcherAIUnkList(cScene* scene)
    {
        mScene = scene;
        Clear();
    }
    virtual ~cPitcherAIUnkList() {}

    void Clear();
    void SetBounds(COORD2 inner, COORD2 outer, cPitcherAIUnk440* owner);
    cPitcherAIUnkEntry* GetUnk268();
    cPitcherAIUnkEntry* GetUnk29C();
};

// A member of cPitcherAIState at 0x440 (0x2F4 bytes, vtable 0x80660E00); its constructor is
// 0x802376A0.
class cPitcherAIUnk440 {
public:
    int mUnk0;                  // 0x000
    cPitcherAIUnkList mList;    // 0x004
    cPitcherAIState* mState;    // 0x2DC
    cPitcherAI* mAI;            // 0x2E0
    cScene* mScene;             // 0x2E4
    float mUnk2E8;              // 0x2E8
    int mUnk2EC;                // 0x2EC

    cPitcherAIUnk440(cPitcherAIState* state, cPitcherAI* ai, cScene* scene);
    virtual ~cPitcherAIUnk440() {}

    void Reset();
    int CheckUnk7C(int*);
    float GetUnkZero();
    int CheckUnkAlt();
    void ClearUnk0();
};

// The state's member at +0x38 (0x3F8 bytes): a pointer back to the state, two 0x1F8-byte
// blocks, then the scene. Its constructor is at 0x8022FF2C.
class cPitcherAIUnk38 {
public:
    // Five 0x2C-byte pitch entries start at +0x4 in each side's table.
    struct PitchTable {
        char mPad0[0x1D0];     // 0x000 layout not yet read
        int mPitchCount;       // 0x1D0
        char mPad1D4[0x24];    // 0x1D4 layout not yet read

        void FinishUpdate();
        void FinishRefresh();
        void Reset(cPitcherAIState* state);
        void Update();
        void Refresh(int side);
    };

    cPitcherAIState* mState;    // 0x000
    PitchTable mTables[2];     // 0x004
    cScene* mScene;             // 0x3F4

    cPitcherAIUnk38(cPitcherAIState* state);
    void SetState(cPitcherAIState* state, int side);
    int GetPitchCount(int side);
    void FinishRefresh(int side);
    void Update(int side);
    void Refresh(int side);
};

// The state's member at +0x734 (4 bytes): it keeps the scene. Its constructor is at 0x802361C0.
class cPitcherAIUnk734 {
public:
    cScene* mScene;             // 0x0

    cPitcherAIUnk734(cScene* scene);
    void Reset();
};

// The pitcher's state, which cPitcherAI makes and owns (0x73C bytes).
class cPitcherAIState {
public:
    cScene* mScene;             // 0x000
    cPitcherAI* mAI;            // 0x004
    int mUnk8;                  // 0x008 0 on reset; other pitcherai.cpp code sets it
    int mUnkC;                  // 0x00C
    float mEffectiveness;       // 0x010 the pitch's effectiveness
    float mAccuracy;            // 0x014 the pitch's accuracy; signed, and readers use its size
    int mUnk18;                 // 0x018 0 on reset
    int mUnk1C;                 // 0x01C
    COORD2 mUnk20;              // 0x020
    COORD2 mTarget;             // 0x028 where the pitch goes
    COORD2 mAim;                // 0x030 +0x20 copied in; the pitch checks compare it with mTarget
    cPitcherAIUnk38 mUnk38;     // 0x038
    int mUnk430;                // 0x430
    int mUnk434;                // 0x434
    cCountdown mCountdown;      // 0x438
    cPitcherAIUnk440 mUnk440;   // 0x440
    cPitcherAIUnk734 mUnk734;   // 0x734
    cPitcherTunables* mTunables; // 0x738 the record named "pitcher"

    cPitcherAIState(cPitcherAI* ai, cScene* scene);
    void Clear();
    void Reset();
    void SetUnk8(int value);
    cBallActor* GetBall();
    bool IsUnk1COne();
    void RefreshPitcher(int side, bool update);

    // The pitch's accuracy, or the debug menu's while its "Override Pitch Accuracy" is on.
    float GetAccuracy() {
        if (gOverridePitchAccuracy)
            return gPitchAccuracy;
        return mAccuracy;
    }

    // The pitch's effectiveness, or the debug menu's while its "Override Pitch Effectiveness" is
    // on.
    float GetEffectiveness() {
        if (gOverridePitchEffectiveness)
            return gPitchEffectiveness;
        return mEffectiveness;
    }
};

// The pitcher's AI, made by the AI manager (0x84 bytes, vtable 0x80660D80). It keeps the
// pitcher's state in mState.
class cPitcherAI : public cAIBase {
public:
    cPitcherAIState* mState;    // 0x04
    cAIManager* mManager;       // 0x08
    char mPadC[0x38];           // 0x0C layout not yet read
    int mUnk44;                 // 0x44 set by event 0x3D
    int mUnk48;                 // 0x48 how many of mUnk4C are in use; Reset reaches it and mUnk4C
                                //      through +0xC, so both may belong to a member there
    int mUnk4C[5];              // 0x4C
    int mUnk60;                 // 0x60 0 on reset; other pitcherai.cpp code sets it to 0 or 1
    char mPad64[0x18];          // 0x64 layout not yet read
    int mUnk7C;                 // 0x7C
    char mPad80[4];             // 0x80 layout not yet read

    cPitcherAI(cAIManager* manager, cScene* scene);
    virtual void Update();
    virtual ~cPitcherAI();

    void Reset();
    void Restart();
    void RefreshPitcher(int side);
    float GetCountdownSeconds();
    bool UseStretch();
    COORD2 GetTarget();
    bool IsWithin(const COORD2* v, float range);
    bool IsOnEdge(const COORD2* v);
    bool AreCloseOnEdge(const COORD2* a, const COORD2* b);
    bool IsExtremeAccuracy();
    bool IsGoodAimOutTargetOut();
    bool IsAimInTargetOut();
    bool IsAimOnEdgeTargetOut();
    bool IsExtremeTargetOut();
    bool IsGoodAimInTargetIn();
    bool IsAimOutTargetIn();
    bool IsCloseOnEdgeTargetIn();
    bool IsExtremeTargetIn();
    bool IsNotGoodAccuracy();
    int GetUnk430();
    void SetUnk60(int value);
    int GetUnk18();
    void SetUnk18();
    void ClearUnk18();
    COORD2 GetPitchTarget();
    COORD2 GetUnk20();
    COORD2 GetAim();
    int GetUnk8();
    cPitcherAIUnk38* GetPitchTables();
    void UpdateState3();
    void HandleEvent(int event);
    void ClearUnk8();
    void ClearUnkCAndUnk18();
    float GetAccuracy();
    float GetEffectiveness();
    int GetUnkC();
    int GetUnk4C(int unused, int index);
    int FindUnk4C(int unused, int value);
    cScene* GetScene();
};

#endif
