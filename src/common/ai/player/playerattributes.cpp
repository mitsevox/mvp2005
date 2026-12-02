// playerattributes.cpp: the player object's second file (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerattributes.cpp" (asserts'
// __FILE__), between player.cpp and playerinjuries.cpp in path order (docs/filemap.md). Built
// inside player_all.cpp. Its __FILE__ references run from 0x8024DF00 to 0x8024E94C. Its end is
// open: the code after 0x8024E94C, up to the injuries file's first reference (0x80250B84), is
// kept here, as player.cpp keeps cPlayerActor, until a reference places it.
#include "common/ai/player/player.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/scene.h"

cPlayerPartA0C::cPlayerPartA0C(cPlayer* player) : mPlayer(player)
{
    Reset();
}

void cPlayerPartA0C::Reset()
{
    mFloat98 = 0.0f;
    mFloat9C = 0.0f;
    mRecords[0].Reset();
    mRecords[1].Reset();
}

cRunnerWatch::cRunnerWatch(cPlayer* player) : mPlayer(player)
{
    for (int i = 0; i < 4; i++)
        mRunners[i].SetWatch(this);
    Reset();
}

void cRunnerWatch::Reset()
{
    mActive = 0;
    for (int i = 0; i < 4; i++)
        mRunners[i].Reset();
}

void cRunnerWatch::Unk8024F810(int active, int unused, int slot, int mode)
{
    if (mActive != 0)
        return;
    mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.Unk801D865C();
    if (mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.mUnk18 != 0) {
        Unk8024FAE0(active);
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (i + 9 == slot) {
            cPlayer* runner = mPlayer->mScene->GetPlayer(slot);
            if (mode == 1)
                mRunners[i].Watch(runner, runner->Unk8035E318());
            else
                mRunners[i].Watch(runner, runner->mTargetBase);
            mActive = active;
        } else {
            mRunners[i].Reset();
        }
    }
}

void cRunnerWatch::Unk8024FAE0(int active)
{
    if (mActive != 0)
        return;
    mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.Unk801D865C();
    for (int i = 0; i < 4; i++) {
        cPlayer* runner = mPlayer->mScene->GetPlayer(i + 9);
        if (runner != 0 && runner->Unk80254984() == 1) {
            cPlayerPart58C& part = *runner;
            if (part.mFloat08 != 0.0f) {
                mRunners[i].Watch(runner, part.mTargetBase);
                mActive = active;
            } else {
                mRunners[i].Watch(runner, part.Unk80255028());
                mActive = active;
            }
        } else {
            mRunners[i].Reset();
        }
    }
}

void cRunnerWatch::Unk8024FBEC(int arg)
{
    bool active = false;
    for (int i = 0; i < 4; i++)
        active |= mRunners[i].Unk8024FD38(arg) != 0;
    if (!active)
        mActive = 0;
}

void cRunnerWatch::Unk8024FC74(int unused)
{
    Reset();
}

void cRunnerWatch::Unk8024FC94()
{
    int i;
    cWatchedRunner* runner = mRunners;
    for (i = 0; i < 4; i++, runner++)
        if (runner->mState == 2)
            break;
    if (i < 4) {
        runner->Unk8024FE4C(mActive);
        Reset();
    }
}

void cWatchedRunner::SetWatch(cRunnerWatch* watch)
{
    mWatch = watch;
}

void cWatchedRunner::Reset()
{
    mState = 0;
    mRunner = 0;
    mBase = -1;
    mBaseReached = -1;
}

void cWatchedRunner::Watch(cPlayer* runner, int base)
{
    if (base > 2)
        return;
    mState = 1;
    mRunner = runner;
    mBase = base;
}

void cWatchedRunner::Reached(int base)
{
    mBaseReached = base;
    mState = 2;
}

void cPlayerRunnerWatch::Reset()
{
    cRunnerWatch::Reset();
    mFloat5C = 0.0f;
    SetFloat74(0.0f);
    mFloat60 = 0.0f;
    mFloat68 = 0.0f;
    mFloat6C = 0.0f;
    mFloatA0 = 0.0f;
    mFloat64 = 0.0f;
    mFloat80 = 0.0f;
    mInt9C = -1;
    mInt94 = -1;
    mInt70 = 0;
    mInt78 = 0;
    mInt7C = 0;
    Unk80250244();
    mFloat8C = 0.0f;
}

void cPlayerRunnerWatch::Unk80250244()
{
    mInt84 = -1;
    mInt88 = 0;
    mFloat80 = 0.0f;
}
