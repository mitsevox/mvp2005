// ferepeat.cpp: a button that repeats while it is held. See ferepeat.h.
#include "common/frontend/ferepeat.h"

// The times are still set, though nothing repeats any more.
cFERepeatTimer::cFERepeatTimer()
{
    mDelay = 0.555f;
    mInterval = 0.18f;
    mUnk8 = 0;
}

// Nothing to stop.
cFERepeatTimer::~cFERepeatTimer() {}

// Would start the wait for the first repeat.
void cFERepeatTimer::Press() {}

// Would end the repeats.
void cFERepeatTimer::Release() {}

// A held button makes no steps of its own.
int cFERepeatTimer::GetSteps()
{
    return 0;
}
