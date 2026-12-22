#include "common/animation/animtimecache.h"
#include "common/animation/chooser.h"
#include <string.h>

extern "C" {
int fn_80386110(cPlayerNode618* node, cAnimationState* state, unsigned int animation,
                unsigned int event, float* time, int flags);
void fn_80386188(cPlayerNode618* node, cAnimationState* state, unsigned int animation,
                 unsigned int event, float* time, int count, int* nodes, COORD3* positions,
                 COORD3* angles, int, int);
}

extern unsigned int lbl_806242B4;
extern signed char lbl_8061EC9C[];

// Forgets every answer, for a player starting a new action.
void cAnimationTimeCache::Init(cPlayer* player)
{
    mPlayer = player;
    mAnswerCount = 0;
    mNextAnswer = 0;
    mCurrent = -1;
}

// Starts a new list of numbers for the next question.
void cAnimationTimeCache::ClearParameters()
{
    memset(&mParameters, 0, sizeof(mParameters));
    mParameterCount = 0;
}

// Adds a number held to low..high, kept to one part in 255 so that a tiny change of it does
// not ask the animation again.
void cAnimationTimeCache::AddParameter(float value, float high, float low)
{
    float level = (value - low) / (high - low) * 255.0f;
    AddParameter((unsigned char)CLAMP(level, 0.0f, 255.0f));
}

// Adds a number to the list. Past the last place, the last one is replaced.
void cAnimationTimeCache::AddParameter(int value)
{
    mParameterCount++;
    if (mParameterCount > kParameterCount)
        mParameterCount = kParameterCount;
    mParameters.mValues[mParameterCount - 1] = value;
    mCurrent = -1;
}

// Says which animations and event the next questions are about.
void cAnimationTimeCache::SetAnimation(unsigned int from, unsigned int animation,
                                       unsigned int event, unsigned int through)
{
    mFrom = from;
    mAnimation = animation;
    mEvent = event;
    mThrough = through;
    mCurrent = -1;
}

// Looks the question up among the kept answers, or returns -1. An answer given for other numbers
// is found too, and marked as changed so that it is worked out again in its place.
int cAnimationTimeCache::Find(int* parametersChanged)
{
    *parametersChanged = 0;
    if (mCurrent >= 0)
        return mCurrent;
    for (int i = 0; i < mAnswerCount; i++) {
        if (mAnswers[i].mAnimation == mAnimation && mAnswers[i].mFrom == mFrom
            && mAnswers[i].mEvent == mEvent && mAnswers[i].mThrough == mThrough) {
            if (memcmp(&mAnswers[i].mParameters, &mParameters, sizeof(mParameters)) != 0)
                *parametersChanged = 1;
            mCurrent = i;
            return i;
        }
    }
    return -1;
}

// Tells how many seconds pass before the event.
float cAnimationTimeCache::GetTime(unsigned int event)
{
    if (event != 0) {
        mEvent = event;
        mCurrent = -1;
    }
    int parametersChanged = 0;
    int index = Find(&parametersChanged);
    if (index == -1 || parametersChanged || !mAnswers[index].mHasTime)
        Fill(&index, 0, 0);
    float time = mAnswers[index].mTime * (5.0f / 65536.0f);
    return time;
}

// Tells where the player has moved to by the event, from the place it starts at.
COORD3 cAnimationTimeCache::GetPosition(unsigned int event)
{
    if (event != 0) {
        mEvent = event;
        mCurrent = -1;
    }
    int parametersChanged = 0;
    int index = Find(&parametersChanged);
    if (index == -1 || parametersChanged || !mAnswers[index].mHasPosition)
        Fill(&index, 1, 0);
    COORD3 position;
    position.x = mAnswers[index].mX * (360.0f / 32768.0f);
    position.y = mAnswers[index].mY * (360.0f / 32768.0f);
    position.z = mAnswers[index].mZ * (360.0f / 32768.0f);
    return position;
}

// Plays the animations ahead to the event and keeps what they gave. When all three
// answers are taken, the first makes room.
void cAnimationTimeCache::Fill(int* index, int wantPosition, int options)
{
    if (*index == -1) {
        if (mAnswerCount < kAnswerCount)
            mAnswerCount++;
        else
            mNextAnswer = 0;
        *index = mNextAnswer;
        mNextAnswer++;
    }
    unsigned int from = mAnswers[*index].mFrom = mFrom;
    unsigned int animation = mAnswers[*index].mAnimation = mAnimation;
    unsigned int event = mAnswers[*index].mEvent = mEvent;
    unsigned int through = mAnswers[*index].mThrough = mThrough;
    mAnswers[*index].mParameters = mParameters;

    if (wantPosition)
        options |= 1;
    float time = 0.0f;
    COORD3 angles = gZeroCoord3;
    COORD3 position = gZeroCoord3;
    cAnimationState state;
    state.mTransform.m = kIdentityMatrix;
    if (from == 0) {
        state.mFlags = cAnimationState::kHasTransform;
    } else {
        state.mKindId = from;
        state.mTime = 0.0f;
        state.mFlags = cAnimationState::kHasTransform | cAnimationState::kHasTime
                     | cAnimationState::kHasKind;
    }
    float throughTime = 0.0f;
    if (through != 0)
        fn_80386110((cPlayerNode618*)mPlayer->mNodes618[0], &state, through, lbl_806242B4,
                    &throughTime, 2);
    int node = lbl_8061EC9C[0];
    fn_80386188((cPlayerNode618*)mPlayer->mNodes618[0], &state, animation, event, &time, 1,
                &node, &position, &angles, 0, 0);
    mAnswers[*index].mTime = (int)((throughTime + time) * (65536.0f / 5.0f));
    mAnswers[*index].mHasTime = 1;
    if (wantPosition) {
        mAnswers[*index].mX = (int)(position.x * (32768.0f / 360.0f));
        mAnswers[*index].mY = (int)(position.y * (32768.0f / 360.0f));
        mAnswers[*index].mZ = (int)(position.z * (32768.0f / 360.0f));
        mAnswers[*index].mHasPosition = 1;
    } else {
        mAnswers[*index].mX = 0;
        mAnswers[*index].mY = 0;
        mAnswers[*index].mZ = 0;
        mAnswers[*index].mHasPosition = 0;
    }
}
