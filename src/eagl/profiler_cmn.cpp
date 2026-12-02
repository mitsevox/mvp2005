// libeaglSNz.a(profiler_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps.
#include "eagl/profiler.h"

using namespace EAGL;

namespace EAGL {

extern bool gFirstProfileFrame;

} // namespace EAGL

// Reads the low hardware timebase word.
inline unsigned int Profiler::GetTick() {
    unsigned int ticks;
    __asm__ volatile("mftb %0, 268" : "=r"(ticks));
    return ticks;
}

// Converts timebase ticks to processor cycles on the GameCube.
inline unsigned int Profiler::GetCycle() {
    return GetTick() * 12;
}

// Replaces the oldest sample and keeps the two window totals current.
inline void ProfilerRegion::History::Record(unsigned int index, float cycles, float value) {
    mTotalCycles -= mCycles[index];
    mCycles[index] = cycles;
    mTotalCycles += cycles;
    mTotalValue -= mValues[index];
    mValues[index] = value;
    mTotalValue += value;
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

// Suspends the active section while its new child is measured.
Profiler::Profiler(ProfilerRegion& region) : mProfileRegion(region), mNextProfile(0), mOpen(false) {
    Profiler* active = gCurrentProfile;
    if (&active->mProfileRegion != &gProfiler) {
        mPreviousProfile = active;
        active->mNextProfile = this;
        mPreviousProfile->CloseProfileSection();
        StartProfileSection();
    }
}

// Starts counting cycles for this section when it is paused.
void Profiler::StartProfileSection() {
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

// Returns timing to the parent or detaches a section already paused by its child.
Profiler::~Profiler() {
    if (mOpen) {
        mProfileRegion.mCycleCount += GetCycle() - mEntryCycleCount;
        mOpen = false;
        Profiler* previous = mPreviousProfile;
        if (!previous->mOpen) {
            gCurrentProfile = previous;
            unsigned int time = GetCycle();
            previous->mOpen = true;
            previous->mEntryCycleCount = time;
        }
    } else if (mNextProfile) {
        mNextProfile->mPreviousProfile = mPreviousProfile;
    }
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

namespace EAGL {

// Profiler overhead and time spent outside named sections.
ProfilerRegion Profiler::gProfiler("PROFILER", 0x00AAAAFF);
ProfilerRegion Profiler::gUnprofiled("UNPROFILED", 0xFFFF50FF);
// gCurrentProfile starts at gRoot in the retained data segment.
Profiler Profiler::gRoot(gUnprofiled);

} // namespace EAGL
