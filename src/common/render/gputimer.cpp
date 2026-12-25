// gputimer.cpp: the debug display of the graphics chip's time that every machine shares. See
// gputimer.h. Built inside render_all.cpp; the file name is ours.
#include "common/render/gputimer.h"

#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"
#include "gc/exception/floatcolor.h"

// Draws a filled bar from the first point to the second, height tall. Only the second point's x is
// used.
void cGPUTimer::DrawBar(const COORD2& left, const COORD2& right, const cFloatColor& color,
                        float height)
{
    COORD2 a;
    COORD2 b;
    COORD2 c;
    a.x = left.x;
    a.y = left.y;
    b.x = right.x;
    b.y = left.y;
    c.x = right.x;
    c.y = left.y + height;
    gRenderManager->DrawTriangle(a, b, c, color);
    a.x = left.x;
    a.y = left.y;
    c.x = right.x;
    c.y = left.y + height;
    b.x = left.x;
    b.y = left.y + height;
    gRenderManager->DrawTriangle(a, b, c, color);
}

// The longest time is a half transparent red bar behind the green one of this picture. A time of 1
// or more is not kept as the longest.
void cGPUTimer::Draw()
{
    float x;
    float y;
    float height = 0.015f;
    x = 0.07f;
    y = 0.12f;
    float time = GetTime();
    DrawDebugText(x, y, "GPU Time %.2f", time * 100.0f);
    DrawDebugText(x, y + 0.028f, "GPU Max %.2f", mLongest * 100.0f);
    COORD2 left;
    COORD2 right;
    left.x = x;
    left.y = y - 0.02f;
    right.y = y - 0.02f;
    if (time > mLongest && time < 1.0f)
        mLongest = time;
    cFloatColor color;
    right.x = mLongest;
    color.SetRed(1.0f);
    color.SetGreen(0.0f);
    color.SetBlue(0.0f);
    color.SetAlpha(0.5f);
    DrawBar(left, right, color, height);
    color.SetRed(0.0f);
    color.SetGreen(1.0f);
    color.SetBlue(0.0f);
    color.SetAlpha(1.0f);
    right.x = time;
    DrawBar(left, right, color, height);
}

// A machine without a timer of its own measures nothing.
float cGPUTimer::GetTime()
{
    return 0.0f;
}

void cGPUTimer::Start()
{
}

void cGPUTimer::Stop()
{
}
