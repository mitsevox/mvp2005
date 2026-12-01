// runneraiprivate.cpp: the runner AI's private side.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runneraiprivate.cpp" (the __FILE__ its
// asserts pass, first at 0x8025D9E0). Built inside runner_all.cpp (the runner folder is one unit).
// Its place there (the object's inner edges are open): cBaseSnapshot (0x8025C960..0x8025CDD8) sits
// just before the private object's constructor (0x8025CDFC), which builds it at +0x9C, and its
// constants follow the runner state names in .rodata (0x805DB110 on), before this file's path;
// where the file starts is not settled. Not written in C++ yet (their asm stays linked): IsValid,
// the functions that take the bases (0x8025CB28, 0x8025CC54, 0x8025CD18), and the range test at
// 0x8025CDD8 (true for 11..16), which is not a snapshot member.
#include "common/ai/runner/runneraiprivate.h"

cBaseSnapshot::cBaseSnapshot(cTeam* team, cRunnerAIPrivate* owner) {
    mTeam = team;
    mOwner = owner;
    Reset();
}

// Forgets the bases taken for the last play.
void cBaseSnapshot::Reset() {
    Clear();
}

// Starts the three-second window: the time now, in seconds of the team's frame count.
void cBaseSnapshot::Start() {
    mStartTime = mTeam->mFrameCount * (1.0f / 60.0f);
}

// No window started, no bases taken.
void cBaseSnapshot::Clear() {
    mTaken = 0;
    mStartTime = -1.0f;
    for (int i = 0; i < 4; i++)
        mBase[i] = -1;
}

// The runner's next base as taken, or -1 with no runner or outside the window (IsValid).
int cBaseSnapshot::GetBase(cPlayer* runner) {
    if (!runner || !IsValid())
        return -1;
    return mBase[runner->mSlot - 9];
}
