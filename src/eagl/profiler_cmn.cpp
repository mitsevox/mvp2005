// libeaglSNz.a(profiler_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps.
#include "eagl/device.h"
#include "eagl/profiler.h"
#include "eagl/singledraw.h"
#include "eagl/viewport.h"
#include "realgraph/realfont/font.h"

using namespace EAGL;

// The timer's ticks since it was started. EAGL counts them unsigned, the game's header signed.
extern "C" unsigned int TIMER_getticks();
// The timer's ticks per second, set by TIMER_init.
extern int lbl_806EEADC;

// The slot of every region's history that the current frame writes.
unsigned int ProfilerRegion::gBufferHead = 0;
// Draws the boxes and bars; made the first time the graphs are drawn.
DrawGouraud* ProfilerRegion::gDrawGouraud = 0;
// One region has its name shown, and the timer moves that on to the next region about once a second.
bool ProfilerRegion::gAutoCycleHighlight = true;
unsigned int ProfilerRegion::gTimerTicks = 0;
unsigned int ProfilerRegion::gHighlightPos = 0;
// The width of the screen, and where the row of graphs starts.
float ProfilerRegion::gScreenWidth = 0.0f;
float ProfilerRegion::gXPosition = 40.0f;
float ProfilerRegion::gYPosition = 380.0f;
ProfilerRegion* ProfilerRegion::gFirstRegion = 0;
ViewPort* ProfilerRegion::gViewport = 0;
// Whether the graphs are drawn, and whether each shows one average bar in place of 32 frames.
bool Profiler::gDrawProfile = false;
bool Profiler::gAverageMode = false;
unsigned int Profiler::gStartFrameCycleCount = 0;
// The section that is running now.
Profiler* Profiler::gCurrentProfile = &Profiler::gRoot;

namespace EAGL {

// The first frame has no start time yet, so its times are left out.
bool gFirstProfileFrame = true;

} // namespace EAGL

// Replaces the oldest sample and keeps the two window totals current.
inline void ProfilerRegion::History::Record(unsigned int index, unsigned int cycles, float value) {
    mTotalCycles -= mCycles[index];
    mCycles[index] = cycles;
    mTotalCycles += cycles;
    mTotalValue -= mValues[index];
    mValues[index] = value;
    mTotalValue += value;
}

// Starts a region's moving window with no samples.
inline ProfilerRegion::History::History() : mTotalCycles(0.0f), mTotalValue(0.0f) {
    for (int i = 0; i < 32; ++i) {
        mValues[i] = 0.0f;
        mCycles[i] = 0.0f;
    }
}

// Registers a region with its label and bar colour.
inline ProfilerRegion::ProfilerRegion(const char* name, unsigned int colour)
    : mName(name), mColour(colour), mCycleCount(0), mHighWaterCycles(0), mHighWaterValue(0.0f),
      mZeroFrames(32), mFlash(0) {
    AddRegionToList();
}

// Removes this region from the list at shutdown.
inline ProfilerRegion::~ProfilerRegion() {
    RemoveRegionFromList();
}

// Draws every region that has had time charged to it lately, as a row of boxed graphs: the boxes
// first, then the bars, then the figures.
void ProfilerRegion::DrawRegions() {
    const float smallestTotal = 0.5f;
    float total = 0.0f;
    if (!gViewport) {
        RenderContext* renderContext = Device::Get()->GetCurrentRenderContext();
        gViewport = renderContext->NewViewPort();
        float width;
        float height;
        renderContext->GetSize(width, height);
        gViewport->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
        gViewport->SetOrthographicScreenSpace(0.0f, 1.0f);
        gScreenWidth = width;
    }
    if (!gDrawGouraud) {
        gDrawGouraud = new DrawGouraud;
        gDrawGouraud->Init();
        gDrawGouraud->GetState()->SetDepthTestMethod(DTM_ALWAYS);
    }

    gViewport->BeginView();
    if (FONTstand)
        FONTstand->states[0] = 0xAAAAAAFF;
    unsigned int index;
    for (int pass = 0; pass < 3; pass++) {
        float x = gXPosition;
        float y = gYPosition;
        index = 0;
        for (ProfilerRegion* region = gFirstRegion; region; region = region->mNextRegion) {
            if (region->mZeroFrames < 32 &&
                (region->mFlash == 0 || region->mHistory.mTotalValue > smallestTotal)) {
                region->DrawRegion(x, y, index, pass, total);
                x += 34.0f;
                index++;
            } else {
                region->mFlash = TIMER_getticks();
            }
        }
        gDrawGouraud->InternalFlush();
    }
    gViewport->EndView();

    if (gAutoCycleHighlight) {
        if (TIMER_getticks() - gTimerTicks >= lbl_806EEADC) {
            gTimerTicks = TIMER_getticks();
            gHighlightPos++;
        }
    } else {
        gTimerTicks = TIMER_getticks();
    }
    if (gHighlightPos >= index)
        gHighlightPos = 0;
}

// Incorporates this frame in the displayed moving average and peak readings.
void ProfilerRegion::ProcessRegion(unsigned int frameTime) {
    float time = mCycleCount;
    float percent = 0.0f;
    if (mCycleCount == 0) {
        if (mZeroFrames < 32)
            ++mZeroFrames;
    } else {
        if (mCycleCount > mHighWaterCycles)
            mHighWaterCycles = mCycleCount;
        mZeroFrames = 0;
        time /= (float)frameTime;
        percent = time * 40.0f;
        if (percent > mHighWaterValue)
            mHighWaterValue = percent;
    }

    mHistory.Record(gBufferHead, mCycleCount, percent);
}

// Draws one part of a region's graph: its box and label's background (0), its bars (1) or its
// figures (2). A region past the right edge wraps to the next row.
void ProfilerRegion::DrawRegion(float x, float y, unsigned int index, int pass, float& total) {
    bool highlighted = false;
    Colour colour(0);
    if (x > gScreenWidth - 32.0f) {
        float originX;
        float originY;
        float width;
        float height;
        float nearZ;
        float farZ;
        gViewport->GetShape(originX, originY, width, height, nearZ, farZ);
        while (x > gScreenWidth - 32.0f) {
            if (gYPosition > originY + height * 0.5f)
                y -= 52.0f;
            else
                y += 52.0f;
            x -= gScreenWidth - 32.0f - gXPosition;
        }
        originX += 1.0f;
    }

    float left = x;
    float labelWidth = 0.0f;
    float labelX = 0.0f;
    float labelY = 0.0f;
    float labelHeight = 0.0f;
    if (index == gHighlightPos && FONTstand) {
        highlighted = true;
        colour = 0x505050FF;
        FONT_getrect8(FONTstand, (const unsigned char*)mName, &labelX, &labelY, &labelWidth,
                      &labelHeight);
    } else {
        colour = 0x000000FF;
    }
    if (mFlash) {
        unsigned int ticks = TIMER_getticks();
        if (ticks - mFlash >= lbl_806EEADC)
            mFlash = 0;
        else if (ticks & 8)
            colour = 0xAA0000FF;
    }

    COORD4 vertex;
    vertex.z = 0.0f;
    vertex.w = 1.0f;
    if (pass == 0) {
        gDrawGouraud->Begin(PT_TRIANGLESTRIP);
        vertex.x = x;
        vertex.y = y;
        gDrawGouraud->AddVertex(vertex, colour);
        vertex.x = x + 32.0f;
        gDrawGouraud->AddVertex(vertex, colour);
        vertex.x = x;
        vertex.y = y + 40.0f;
        gDrawGouraud->AddVertex(vertex, colour);
        vertex.x = x + 32.0f;
        gDrawGouraud->AddVertex(vertex, colour);
        gDrawGouraud->End();
        if (highlighted && FONTstand) {
            if (x > gScreenWidth * 0.5f)
                left = x + (32.0f - labelWidth);
            gDrawGouraud->Begin(PT_TRIANGLESTRIP);
            vertex.x = left + labelX;
            vertex.y = y + labelY + 40.0f + 3.0f;
            gDrawGouraud->AddVertex(vertex, 0x000000FF);
            vertex.x = left + labelX + labelWidth;
            gDrawGouraud->AddVertex(vertex, 0x000000FF);
            vertex.x = left + labelX;
            vertex.y += labelHeight;
            gDrawGouraud->AddVertex(vertex, 0x000000FF);
            vertex.x = left + labelX + labelWidth;
            gDrawGouraud->AddVertex(vertex, 0x000000FF);
            gDrawGouraud->End();
        }
        float value = mHistory.mTotalValue;
        total += value;
    }
    float bottom = y + 40.0f;
    if (pass == 1) {
        if (Profiler::gAverageMode) {
            float value = mHistory.mTotalValue;
            if (this == &Profiler::gProfiler)
                value += 1280.0f - total;
            value /= 32.0f;
            gDrawGouraud->Begin(PT_TRIANGLESTRIP);
            vertex.x = left;
            vertex.y = bottom;
            gDrawGouraud->AddVertex(vertex, mColour);
            vertex.x = left + 32.0f;
            gDrawGouraud->AddVertex(vertex, mColour);
            vertex.x = left;
            vertex.y = bottom - value;
            gDrawGouraud->AddVertex(vertex, mColour);
            vertex.x = left + 32.0f;
            gDrawGouraud->AddVertex(vertex, mColour);
            gDrawGouraud->End();
        } else {
            float idle = 0.0f;
            if (this == &Profiler::gProfiler)
                idle = (1280.0f - total) / 32.0f;
            gDrawGouraud->Begin(PT_LINELIST);
            History& history = mHistory;
            unsigned int sample = gBufferHead;
            do {
                vertex.x = left;
                vertex.y = bottom;
                gDrawGouraud->AddVertex(vertex, mColour);
                left += 1.0f;
                vertex.y = bottom - (history.mValues[sample++] + idle);
                gDrawGouraud->AddVertex(vertex, mColour);
                if (sample >= 32)
                    sample = 0;
            } while (sample != gBufferHead);
            gDrawGouraud->End();
        }
    }
    gDrawGouraud->InternalFlush();
    if (pass == 2 && FONTstand) {
        float percent = mHistory.mTotalValue;
        if (this == &Profiler::gProfiler)
            percent += 1280.0f - total;
        percent = percent * 100.0f / 1280.0f;
        float textX = left + 2.0f;
        float textY = bottom - 40.0f + 5.0f;
        if (percent < 0.995f) {
            percent *= 100.0f;
            int hundredths = (int)(percent + (percent >= 0.0f ? 0.5f : -0.5f));
            FONT_drawtextfa(FONTstand, textX, textY, ".%02d", hundredths);
        } else if (percent < 9.95f) {
            FONT_drawtextfa(FONTstand, textX, textY, "%.1f", percent);
        } else {
            FONT_drawtextfa(FONTstand, textX + 4.0f, textY, "%.0f", percent);
        }
        if (highlighted) {
            if (x > gScreenWidth * 0.5f)
                x += 32.0f - labelWidth;
            FONT_drawtextfa(FONTstand, x, bottom + 3.0f, "%s", mName);
        }
    }
}

// Rolls the profiler window and clears the section totals for the next frame.
void Profiler::ProcessProfile() {
    unsigned int frameTime = GetCycle() - gStartFrameCycleCount;
    gStartFrameCycleCount = GetCycle();
    Profiler profiler(gProfiler);
    if (gFirstProfileFrame) {
        gFirstProfileFrame = false;
    } else {
        for (ProfilerRegion* region = ProfilerRegion::gFirstRegion; region; region = region->mNextRegion)
            region->ProcessRegion(frameTime);
        if (++ProfilerRegion::gBufferHead >= 32)
            ProfilerRegion::gBufferHead = 0;
        if (gDrawProfile)
            ProfilerRegion::DrawRegions();
    }
    for (ProfilerRegion* region = ProfilerRegion::gFirstRegion; region; region = region->mNextRegion)
        region->mCycleCount = 0;
}

// Puts the new region first in the frame's region list.
void ProfilerRegion::AddRegionToList() {
    mNextRegion = gFirstRegion;
    gFirstRegion = this;
}

// Reconnects the region list around a region going out of scope.
void ProfilerRegion::RemoveRegionFromList() {
    if (gFirstRegion == this) {
        gFirstRegion = mNextRegion;
        return;
    }

    ProfilerRegion* previous = gFirstRegion;
    while (previous->mNextRegion != this && previous->mNextRegion)
        previous = previous->mNextRegion;
    if (previous->mNextRegion == this)
        previous->mNextRegion = mNextRegion;
}

// Starts counting cycles for this section when it is paused.
void Profiler::OpenProfileSection() {
    if (mOpen)
        return;
    gCurrentProfile = this;
    unsigned int time = GetCycle();
    mOpen = true;
    mEntryCycleCount = time;
}

// Adds the running section's latest interval to its region.
void Profiler::CloseProfileSection() {
    if (!mOpen)
        return;
    mProfileRegion.mCycleCount += GetCycle() - mEntryCycleCount;
    mOpen = false;
}

// Suspends the active section while its new child is measured.
Profiler::Profiler(ProfilerRegion& region) : mProfileRegion(region), mNextProfile(0), mOpen(false) {
    if (&gCurrentProfile->mProfileRegion != &gProfiler)
        Interrupt();
}

// Returns timing to the parent or detaches a section already paused by its child.
Profiler::~Profiler() {
    if (mOpen) {
        CloseProfileSection();
        mPreviousProfile->OpenProfileSection();
    } else if (mNextProfile) {
        mNextProfile->mPreviousProfile = mPreviousProfile;
    }
}

namespace EAGL {

// Profiler overhead and time spent outside named sections.
ProfilerRegion Profiler::gProfiler("PROFILER", 0x00AAAAFF);
ProfilerRegion Profiler::gUnprofiled("UNPROFILED", 0xFFFF50FF);
Profiler Profiler::gRoot(gUnprofiled);

} // namespace EAGL
