// ferepeat.cpp: a button that repeats while it is held. See ferepeat.h.
#include "common/frontend/ferepeat.h"

cFERepeatTimer::cFERepeatTimer()
{
    mDelay = 0.555f;
    mInterval = 0.18f;
    mUnk8 = 0;
}

cFERepeatTimer::~cFERepeatTimer() {}

void cFERepeatTimer::Press() {}

void cFERepeatTimer::Release() {}

int cFERepeatTimer::GetSteps()
{
    return 0;
}
