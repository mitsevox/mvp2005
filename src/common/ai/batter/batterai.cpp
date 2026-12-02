// batterai.cpp: cBatterAI, the batter's AI. Name: EA's path string
// "/mvp2004/source/common/ai/batter/batterai.cpp" (the asserts' __FILE__). Built inside
// batter_all.cpp (the batter object is one unit). In progress: the functions not yet written in
// C stay in the linked assembly.
#include <math.h>
#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/sceneobject.h"

// Frees the batter AI.
cBatterAI::~cBatterAI() {
}

// Puts the batter AI back in its starting state (the AI manager calls it).
void cBatterAI::Reset() {
    Init();
}

// Runs the CPU batter for this frame.
void cBatterAI::Update() {
    mCPU.Update();
}

// The manager's event 0x8017AFA0: clears a word of mUnkE0.
void cBatterAI::OnEvent8017AFA0() {
    mUnkE0.Unk801D7FCC();
}

// The manager's event 0x8017B4A0: waits 2 seconds in state 7.
void cBatterAI::OnEvent8017B4A0(int unused) {
    StartWait(2.0f);
}

// The manager's event 0x8017B4F8: sets mUnk28C to (1, 0), then its second word to 4 when mUnk124
// is 2 and the first is still set, and runs the CPU batter's part.
void cBatterAI::OnEvent8017B4F8() {
    mUnk28C.Set(1, 0);
    if (mUnk124 == 2 && mUnk28C.mA)
        mUnk28C.SetB(4);
    mCPU.Unk801D5CBC();
}

// The manager's event 0x8017B83C: goes to state 7 with no wait.
void cBatterAI::OnEvent8017B83C(int unused) {
    StartWait(0.0f);
}

// The manager's event 0x8017B5F4: clears mUnk28C's first word. With flag set it goes to state 7
// with no wait. Otherwise state 4 becomes 9, and when mUnk288 is 3, 4 or 7 the AI goes to state 4,
// first calling Unk801CF1BC and setting mUnk288 to 4 for the kinds IsBatterKind looks for.
void cBatterAI::OnEvent8017B5F4(int flag) {
    mUnk28C.mA = 0;
    if (flag) {
        StartWait(0.0f);
        return;
    }
    if (mState == 4)
        SetState(9);
    if (mUnk288 == 3 || mUnk288 == 4 || mUnk288 == 7) {
        if (IsBatterKind()) {
            Unk801CF1BC();
            mUnk288 = 4;
            SetState(4);
        } else {
            SetState(4);
        }
    }
}

// The manager's event 0x8017B658: goes to state 7 with no wait for the kinds of batter
// IsBatterKind looks for, then passes value to mUnkE0.
void cBatterAI::OnEvent8017B658(int value) {
    if (IsBatterKind())
        StartWait(0.0f);
    mUnkE0.Unk801D801C(value);
}

// Called by the AI manager's 0x8017E374: runs Unk801C2284, then mUnk8 with the scene, then the
// CPU batter's part.
void cBatterAI::Unk801C3330() {
    Unk801C2284();
    mUnk8.Unk801D7AC4(mScene);
    mCPU.Unk801D6108();
}

// Returns Unk801C34D0's point in a and Unk801C342C's in b (the AI manager and the runner code
// call it).
void cBatterAI::Unk801C33B0(COORD3* a, COORD3* b) {
    *a = Unk801C34D0();
    *b = Unk801C342C();
}

// Moves the batter AI to state; in a scene of kind 2, state 9 becomes 0.
void cBatterAI::SetState(int state) {
    if (mScene->mMode == 2 && state == 9)
        state = 0;
    mState = state;
}

// Returns the first point of mUnk29C[1].
COORD3 cBatterAI::Unk801C34D0() {
    return mUnk29C[1].mA;
}

// Unk801C34F4's value plus 2.
float cBatterAI::Unk801C36AC() {
    const float offset = 2.0f;
    float value = Unk801C34F4();
    return value + offset;
}

// Sorts mUnk144: 0 when it is at least 1, 2 when it is at most -1, otherwise 1.
int cBatterAI::Unk801C3E28() {
    if (mUnk144 >= 1.0f)
        return 0;
    if (mUnk144 <= -1.0f)
        return 2;
    return 1;
}

// The state machine's step in state 6 (fn_801C4530): nothing.
void cBatterAI::UpdateState6() {
}

// The state machine's step in state 5 (fn_801C4530): Unk801C4F98.
void cBatterAI::UpdateState5() {
    Unk801C4F98();
}

// The heading, in degrees, of Unk801C5C70's vector for a and b: its x against its z.
// fn_801C9D28 calls it with Unk801C5BD4's point and mUnk158.
float cBatterAI::Unk801C5D20(const COORD3* a, const COORD3* b) {
    COORD3 v = Unk801C5C70(a, b);
    float angle = atan2f(v.x, v.z);
    return angle * (180.0f / 3.141593f);
}

// Whether mUnk1DC is above 0; fn_801C8790 tests it.
bool cBatterAI::Unk801C8154() {
    return mUnk1DC > 0.0f;
}

// Takes Unk801C8170's value and hands it to Unk801C7F38 and Unk801CB8B0; fn_801C8790 calls it
// when its words at 0x128 and 0x130 are both 5.
void cBatterAI::Unk801C97AC() {
    float value = Unk801C8170();
    Unk801C7F38(value);
    Unk801CB8B0(value);
}

// Takes Unk801C8240's value and hands it to Unk801C8014 and Unk801CB8B0; fn_801C8790 calls it
// when its word at 0x130 is 5 and the one at 0x128 is not.
void cBatterAI::Unk801C97F4() {
    float value = Unk801C8240();
    Unk801C8014(value);
    Unk801CB8B0(value);
}

// Runs Unk801CB360; fn_801CD2CC calls it while mUnk1A8 is 0 to 3.
void cBatterAI::Unk801CB324() {
    Unk801CB360();
}

// Clears mUnk150; fn_801CD2CC calls it when mUnk1A8 is 4.
void cBatterAI::Unk801CB344() {
    mUnk150 = gZeroCoord2;
}

// The limits of a point's y: fn_801CDA84 counts a point below -1.3 or above 1.3 as outside.
// The pitcher code (0x80233C4C) reads them too.
float cBatterAI::Unk801CDA6C() {
    return -1.3f;
}

float cBatterAI::Unk801CDA78() {
    return 1.3f;
}

// Sets mUnk1CC; the player code (0x80245618) calls it on the AI manager's batter AI.
void cBatterAI::Unk801CE9CC() {
    mUnk1CC = 1;
}

// Runs mUnk8's Unk801D7AC4 with the scene; the animation code (0x802A36D8) calls it.
void cBatterAI::Unk801CE9D8() {
    mUnk8.Unk801D7AC4(mScene);
}

// Returns entry i's first point, i held to 0..2.
COORD3 cBatterAI::Unk801CEA44(int i) {
    i = i > 2 ? 2 : (i < 0 ? 0 : i);
    return mUnk29C[i].mA;
}

// Returns entry i's second point, i held to 0..2.
COORD3 cBatterAI::Unk801CEA90(int i) {
    i = i > 2 ? 2 : (i < 0 ? 0 : i);
    return mUnk29C[i].mB;
}

// Sorts Unk801CEB34's value: 0 below -1, 2 above 1, otherwise 1.
int cBatterAI::Unk801CEADC() {
    float value = Unk801CEB34();
    if (value < -1.0f)
        return 0;
    if (value > 1.0f)
        return 2;
    return 1;
}

// Sets mUnk1F4; the player code (0x80245568) calls it on the AI manager's batter AI.
void cBatterAI::Unk801D0288() {
    mUnk1F4 = 1;
}

// 1 when mB is 1, 2, 4, 6 or 7; 0 otherwise.
int cBatterAIUnkPair::Unk801D0294() {
    switch (mB) {
    case 1:
    case 2:
    case 4:
    case 6:
    case 7:
        return 1;
    case 0:
    case 3:
    case 5:
        return 0;
    }
    return 0;
}

// 1 when mB is 4 to 7; 0 otherwise.
int cBatterAIUnkPair::Unk801D02E0() {
    switch (mB) {
    case 4:
    case 5:
    case 6:
    case 7:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
        return 0;
    }
    return 0;
}

// 0 when mB is 0, 1 when it is 1 to 3 or 7, 2 when it is 4 to 6, 0 for any other value.
int cBatterAIUnkPair::Unk801D0314() {
    switch (mB) {
    case 0:
        return 0;
    case 1:
    case 2:
    case 3:
    case 7:
        return 1;
    case 4:
    case 5:
    case 6:
        return 2;
    }
    return 0;
}

// 1 when mB is 2 or 3; 0 otherwise.
int cBatterAIUnkPair::Unk801D0368() {
    switch (mB) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
        return 0;
    case 2:
    case 3:
        return 1;
    }
    return 0;
}
