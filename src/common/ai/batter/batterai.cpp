// batterai.cpp: cBatterAI, the batter's AI. Name: EA's path string
// "/mvp2004/source/common/ai/batter/batterai.cpp" (the asserts' __FILE__). Built inside
// batter_all.cpp (the batter object is one unit). In progress: the functions not yet written in
// C stay in the linked assembly.
#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/scene.h"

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

// Moves the batter AI to state; in a scene of kind 2, state 9 becomes 0.
void cBatterAI::SetState(int state) {
    if (mScene->mMode == 2 && state == 9)
        state = 0;
    mState = state;
}
