#ifndef EAGL_PROFILER_H
#define EAGL_PROFILER_H

#include "eagl/base.h"

namespace EAGL {

class DrawGouraud;
class ViewPort;

// One timing region with a rolling window of the last 32 frames.
// Retail libmatd.a, InstanceCrowd.o .debug 0x1165B.
class ProfilerRegion {
public:
    // Retail libmatd.a, InstanceCrowd.o .debug 0x11884.
    struct History {
        float mCycles[32];
        float mTotalCycles;
        float mValues[32];
        float mTotalValue;

        History();
        void Record(unsigned int index, float cycles, float value);
    };

    const char* mName;
    History mHistory;
    Colour mColour;
    unsigned int mCycleCount;
    unsigned int mHighWaterCycles;
    float mHighWaterValue;
    unsigned int mZeroFrames;
    unsigned int mFlash;
    ProfilerRegion* mNextRegion;

    static float gXPosition;
    static float gYPosition;
    static DrawGouraud* gDrawGouraud;
    static unsigned int gBufferHead;
    static bool gAutoCycleHighlight;
    static unsigned int gHighlightPos;
    static unsigned int gTimerTicks;
    static ProfilerRegion* gFirstRegion;
    static ViewPort* gViewport;
    static float gScreenWidth;

    ProfilerRegion(const char* name, unsigned int colour);
    ~ProfilerRegion();
    void AddRegionToList();
    void RemoveRegionFromList();
    void ProcessRegion(unsigned int frameTime);
    static void DrawRegions();
};

// A scoped timing section which pauses its parent until it closes.
// Retail libmatd.a, InstanceCrowd.o .debug 0x10D11.
class Profiler {
public:
    ProfilerRegion& mProfileRegion;
    Profiler* mPreviousProfile;
    Profiler* mNextProfile;
    unsigned int mEntryCycleCount;
    bool mOpen;

    static bool gDrawProfile;
    static bool gAverageMode;
    static unsigned int gStartFrameCycleCount;
    static Profiler* gCurrentProfile;
    static ProfilerRegion gProfiler;
    static ProfilerRegion gUnprofiled;
    static Profiler gRoot;

    Profiler(ProfilerRegion& region);
    ~Profiler();
    void StartProfileSection();
    void CloseProfileSection();
    static void ProcessProfile();
    // Reads the low hardware timebase word.
    static unsigned int GetTick() {
        unsigned int ticks;
        __asm__ volatile("mftb %0, 268" : "=r"(ticks));
        return ticks;
    }
    // Converts timebase ticks to processor cycles on the GameCube.
    static unsigned int GetCycle() { return GetTick() * 12; }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
};

} // namespace EAGL

#endif
