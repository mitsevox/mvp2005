// nativegputimer.cpp: the GameCube's part of the graphics chip's timer. See gputimer.h. Built
// inside render_all.cpp; the file name is ours.
#include "common/render/gputimer.h"

#include "gamelib/gamelib.h"

cGPUTimer* gGPUTimer = 0;

void cNativeGPUTimer::Start()
{
}

void cNativeGPUTimer::Stop()
{
}

// Nothing is measured on the GameCube, so there is nothing to give back.
float cNativeGPUTimer::GetTime()
{
    return 0.0f;
}

// Makes the timer unless there is one.
void cGPUTimer::Create()
{
    if (!gGPUTimer)
        gGPUTimer = new ((cMemHeap*)0) cNativeGPUTimer;
}

// Frees the timer. The pointer is not cleared.
void cGPUTimer::Destroy()
{
    if (gGPUTimer)
        delete gGPUTimer;
}

void cGPUTimer::ShutDown()
{
    Destroy();
}

cNativeGPUTimer::cNativeGPUTimer()
{
    mTime = 0.0f;
}
