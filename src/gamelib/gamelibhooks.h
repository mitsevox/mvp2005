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

// One entry of the table below. Nothing in this build sets it to anything else.
struct cLibraryTableEntry {
    cLibraryTableEntry() : mUnk0(-1), mUnk4(0), mUnk8(0) {}

    int mUnk0;
    int mUnk4;
    int mUnk8;
};

// One size of block, how many of them there are, and how many more are made at a time. The numbers
// fit that. Nothing in this build reads them.
struct cAptBlockSize {
    int mBlockSize;
    int mCount;
    int mUnk8; // the same as mCount in every one
    int mUnkC;
};

// What GetAptSettings and GetAptExtraSettings of the table below give: one set or the other, by the
// number the table ends with. Nothing in this build calls them.
struct cAptSettings {
    const char* mName;
    int mUnk4;
    int mUnk8;
    int mUnkC;
    int mUnk10;
    int mUnk14;
    int mUnk18;
    const cAptBlockSize* mUnk1C;
};

struct cAptExtraSettings {
    int mUnk0;
    int mUnk4;
    int mUnk8;
    int mUnkC;
};

// A set of tables the game gives the library. Nothing in this build reads it. What the numbers are
// is in the game's own class (gc/exception/main.cpp).
class cLibraryTables {
public:
    virtual cLibraryTableEntry* GetEntry(int index) = 0;
    virtual cLibraryTableEntry* GetEntries() = 0;
    virtual int GetUnusedNumber1() = 0;
    virtual int GetCount() = 0;
    virtual int GetUnusedNumber2() = 0;
    virtual void SetSet(int set) = 0;
    virtual int GetSet() = 0;
    virtual int GetUnusedNumber3() = 0;
    virtual const cAptSettings* GetAptSettings() = 0;
    virtual const cAptExtraSettings* GetAptExtraSettings() = 0;
    virtual int GetUnusedNumber4() = 0;
    virtual int GetUnusedNumber5() = 0;
    virtual int GetUnusedNumber6() = 0;
    virtual int GetUnusedNumber7() = 0;
};

extern const cAptBlockSize gAptBlockSizes[14];
extern const cAptSettings gAptSettings1;
extern const cAptSettings gAptSettings2;
extern const cAptExtraSettings gAptExtraSettings1;
extern const cAptExtraSettings gAptExtraSettings2;

extern cRenderManager* gLibraryRenderManager;
extern cLibraryTables* gLibraryTables;
extern void (*gAllocationHook)();
extern cTuningArchiveAccess* gTuningArchiveAccess;
extern cCurveInterpolator* gCurveInterpolator;
extern int gTuningMemberCapacity; // how many settings one tuning record can have

extern int gPoolMemoryTag;
extern int gUnusedMemoryTag1;
extern int gUnusedMemoryTag2;
extern int gUnusedMemoryTag3;
extern int gUnusedMemoryTag4;

// The numbers the library's memory allocations are tagged with. Only the first is read, by the
// pooled allocator.
inline void SetMemoryTags(int pool, int unused1, int unused2, int unused3, int unused4)
{
    gPoolMemoryTag = pool;
    gUnusedMemoryTag1 = unused1;
    gUnusedMemoryTag2 = unused2;
    gUnusedMemoryTag3 = unused3;
    gUnusedMemoryTag4 = unused4;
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
