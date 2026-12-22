// fescreenanim.cpp: the animations of a menu screen. See fescreenanim.h.
#include "common/frontend/fescreenanim.h"

#include "common/frontend/femanager.h"
#include "realcore/realmath.h"

#include <math.h>

float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent,
                              float t);

// A step that has just ended is still played once, so that the screen gets to the end of it.
bool cFEAnimKey::IsActive(float time) const
{
    if ((time >= mStartTime && time <= mEndTime) || (time >= mEndTime && !mDone))
        return true;
    return false;
}

// Times are in seconds, and the front end runs 60 frames in one.
void cFEScreenAnim::Start()
{
    mPlaying = 1;
    mStartTime = cFEManager::sFrameCount * (1.0f / 60.0f);
}

// The animation is as long as the step that ends last.
void cFEScreenAnim::AddKey(cFEAnimKey* key)
{
    mLength = key->GetEndTime() > mLength ? key->GetEndTime() : mLength;
    key->mNext = mFirstKey;
    mFirstKey = key;
}

// The steps belong to the animation.
cFEScreenAnim::~cFEScreenAnim()
{
    while (mFirstKey) {
        cFEAnimKey* key = mFirstKey;
        mFirstKey = key->mNext;
        delete key;
    }
}

// An animation that loops counts the time from the start of the round it is in.
bool cFEScreenAnim::NextKey(float time)
{
    time -= mStartTime;
    if (mLoops)
        time -= (float)floor(time / mLength) * mLength;
    if (mKey)
        mKey = mKey->mNext;
    else
        mKey = mFirstKey;
    while (mKey) {
        if (mKey->IsActive(time)) {
            mKey->mDone = 0;
            return true;
        }
        mKey = mKey->mNext;
    }
    if (time > mLength)
        mPlaying = 0;
    return false;
}

// The amount goes from 0 to 1 over the step. One that eases starts and ends slowly.
void cFEScreenAnim::GetKey(float time, int* from, int* to, float* amount)
{
    time -= mStartTime;
    if (mLoops)
        time -= (float)floor(time / mLength) * mLength;
    *from = mKey->mFrom;
    *to = mKey->mTo;
    if (time == 0.0f) {
        *amount = 0.0f;
    } else {
        float length = mKey->mEndTime - mKey->mStartTime;
        *amount = length != 0.0f ? (time - mKey->mStartTime) / length : 1.0f;
    }
    if (*amount >= 1.0f)
        mKey->mDone = 1;
    *amount = *amount > 1.0f ? 1.0f : *amount < 0.0f ? 0.0f : *amount;
    if (mKey->mSmooth)
        *amount = InterpolateCubicHermite(0.0f, 1.0f, 0.0f, 0.0f, *amount);
}

// Every step but the last counts as done, and the last one is played next.
void cFEScreenAnim::Finish()
{
    mStartTime = 0.0f;
    float lastTime = 0.0f;
    cFEAnimKey* last = mFirstKey;
    for (cFEAnimKey* key = mFirstKey; key; key = key->mNext) {
        if (key->mEndTime > lastTime) {
            lastTime = key->mEndTime;
            last = key;
        }
        key->mDone = 1;
    }
    last->mDone = 0;
}
