// pitcherai.cpp: the pitcher's AI (EA's /mvp2004/source/common/ai/pitcher/pitcherai.cpp).
// In progress: the functions are in EA's order, with the ones not yet written left out.
#include "common/ai/pitcher/pitcherai.h"

// Made by the AI manager for the scene: builds the pitcher's state, then resets.
cPitcherAI::cPitcherAI(cAIManager* manager, cScene* scene)
{
    mState = new (0) cPitcherAIState(this, scene);
    mManager = manager;
    Reset();
}

cPitcherAI::~cPitcherAI()
{
    if (mState)
        delete mState;
}

// The AI manager's reset of all its AIs calls this.
void cPitcherAI::Restart()
{
    Reset();
}

COORD2 cPitcherAI::GetUnk28()
{
    return mState->mUnk28;
}

int cPitcherAI::GetUnk430()
{
    return mState->mUnk430;
}

void cPitcherAI::SetUnk60(int value)
{
    mUnk60 = value;
}

// Zeroes the state's three vectors and six of its other values; Reset and other pitcherai.cpp
// code call it.
void cPitcherAIState::Clear()
{
    mUnk20 = gZeroCoord2;
    mUnk28 = gZeroCoord2;
    mUnk30 = gZeroCoord2;
    mUnkC = 0;
    mUnk10 = 0.0f;
    mUnk14 = 0.0f;
    mUnk1C = 0;
    mUnk430 = 0;
    mUnk434 = 0;
}

void cPitcherAIState::SetUnk8(int value)
{
    mUnk8 = value;
}
