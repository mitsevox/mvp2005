// gamelibhooks.h: what the game hands EA's gamelib when it starts: the sizes of the library's
// tables, and the objects it calls back for files, curves and heap samples. The names are ours.
#ifndef GAMELIBHOOKS_H
#define GAMELIBHOOKS_H

class cRenderManager;
class cTuningArchiveAccess;

// Finds a value on the curve between two points, for the library's animation blends.
class cCurveInterpolator {
public:
    virtual float Interpolate(float from, float to, float fromSlope, float toSlope,
                              float fraction) = 0;
};

// One entry of the table below. In progress.
struct Unk80357A80 {
    Unk80357A80() : mUnk0(-1), mUnk4(0), mUnk8(0) {}

    int mUnk0;
    int mUnk4;
    int mUnk8;
};

// A table the game gives the library. In progress: it has ten more virtual functions, and nothing in
// this build reads it.
class Unk803579C0 {
public:
    virtual Unk80357A80* GetEntry(int index) = 0;
    virtual Unk80357A80* GetEntries() = 0;
    virtual int Slot3() = 0;
    virtual int GetCount() = 0;
};

extern cRenderManager* gLibraryRenderManager;
extern Unk803579C0* gUnk80624230;
extern void (*gAllocationHook)();
extern cTuningArchiveAccess* gTuningArchiveAccess;
extern cCurveInterpolator* gCurveInterpolator;

extern int gPoolMemoryTag;
extern int gUnk80624238;
extern int gUnk8062423C;
extern int gUnk80624240;
extern int gUnk80624244;

// The numbers the library's memory allocations are tagged with. In progress: only the first is
// read, by the pooled allocator.
inline void SetMemoryTags(int pool, int unk38, int unk3C, int unk40, int unk44)
{
    gPoolMemoryTag = pool;
    gUnk80624238 = unk38;
    gUnk8062423C = unk3C;
    gUnk80624240 = unk40;
    gUnk80624244 = unk44;
}

inline void SetCurveInterpolator(cCurveInterpolator* interpolator)
{
    gCurveInterpolator = interpolator;
}

extern int gAnimationEndEvent;
extern int gDefaultActionState;
extern const char* gLibraryActionStateNames;

// The event that tells of an animation's end, the library's default action state, and the names of
// all the states in one string.
inline void SetActionStates(int endEvent, int defaultState, const char* names)
{
    gAnimationEndEvent = endEvent;
    gDefaultActionState = defaultState;
    gLibraryActionStateNames = names;
}

extern int gDefaultTableCapacity;
extern int gPrimaryTableCapacity;
extern int gSecondaryTableCapacity;
extern int gFallbackTableCapacity;
extern int gCompanionTableCapacity;

// How many records each of the tuning tables (tunables.h) has room for.
inline void SetTuningTableCapacities(int defaults, int primary, int secondary, int fallback, int companion)
{
    gDefaultTableCapacity = defaults;
    gPrimaryTableCapacity = primary;
    gSecondaryTableCapacity = secondary;
    gFallbackTableCapacity = fallback;
    gCompanionTableCapacity = companion;
}

#endif
