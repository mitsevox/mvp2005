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

// Moves the batter AI to state; in a scene of kind 2, state 9 becomes 0.
void cBatterAI::SetState(int state) {
    if (mScene->mMode == 2 && state == 9)
        state = 0;
    mState = state;
}
