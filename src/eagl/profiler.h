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
        void Record(unsigned int index, unsigned int cycles, float value);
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
    void DrawRegion(float x, float y, unsigned int index, int pass, float& total);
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
    static ProfilerRegion gProfiler EAGL_DATA;
    static ProfilerRegion gUnprofiled EAGL_DATA;
    static Profiler gRoot EAGL_DATA;

    Profiler(ProfilerRegion& region);
    ~Profiler();
    void OpenProfileSection();
    void CloseProfileSection();
    static void ProcessProfile();
    // Pauses the section that is running and times this one inside it.
    void Interrupt() {
        mPreviousProfile = gCurrentProfile;
        gCurrentProfile->mNextProfile = this;
        mPreviousProfile->CloseProfileSection();
        OpenProfileSection();
    }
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

namespace EAGLInternal {

// A profiler region of EAGL's own (InstanceCrowd.o .debug 0x123AB). In the debug library it holds
// a ProfilerRegion; the library the game shipped with was built without the profiler, so here it
// keeps nothing.
class InternalProfilerRegion {
public:
    InternalProfilerRegion(const char* description, unsigned int graphcolour) {}
};

} // namespace EAGLInternal

// What the profiler charges drawing time to; rendermethod.cpp defines them.
extern EAGLInternal::InternalProfilerRegion ProfilePolySubmission;
extern EAGLInternal::InternalProfilerRegion ProfileStateChanges;
extern EAGLInternal::InternalProfilerRegion ProfileSkinning;
extern EAGLInternal::InternalProfilerRegion ProfileMemoryFlushing;
extern EAGLInternal::InternalProfilerRegion ProfileUseTexture;
extern EAGLInternal::InternalProfilerRegion ProfileDrawSetup;
extern EAGLInternal::InternalProfilerRegion ProfileMemCopies;
extern EAGLInternal::InternalProfilerRegion ProfileDeferredDraws;

#endif
