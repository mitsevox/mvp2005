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

// One size of block, how many of them there are, and how many more are made at a time. In progress:
// the numbers fit that, but nothing in this build reads them.
struct Unk805F30EC {
    int mBlockSize;
    int mCount;
    int mUnk8; // the same as mCount in every one
    int mUnkC;
};

// What the table's eleventh and twelfth functions give: one set or the other, by the number the table
// ends with. In progress: nothing in this build calls them.
struct Unk805F31CC {
    const char* mName;
    int mUnk4;
    int mUnk8;
    int mUnkC;
    int mUnk10;
    int mUnk14;
    int mUnk18;
    const Unk805F30EC* mUnk1C;
};

struct Unk805F320C {
    int mUnk0;
    int mUnk4;
    int mUnk8;
    int mUnkC;
};

extern const Unk805F30EC gUnk805F30EC[14];
extern const Unk805F31CC gUnk805F31CC;
extern const Unk805F31CC gUnk805F31EC;
extern const Unk805F320C gUnk805F320C;
extern const Unk805F320C gUnk805F321C;

extern cRenderManager* lbl_8062422C;
extern Unk803579C0* lbl_80624230;
extern void (*lbl_80624248)();
extern cTuningArchiveAccess* lbl_8062426C;
extern cCurveInterpolator* lbl_80624274;

extern int lbl_80624234;
extern int lbl_80624238;
extern int lbl_8062423C;
extern int lbl_80624240;
extern int lbl_80624244;

// The numbers the library's memory allocations are tagged with. In progress: only the first is
// read, by the pooled allocator.
inline void SetMemoryTags(int pool, int unk38, int unk3C, int unk40, int unk44)
{
    lbl_80624234 = pool;
    lbl_80624238 = unk38;
    lbl_8062423C = unk3C;
    lbl_80624240 = unk40;
    lbl_80624244 = unk44;
}

inline void SetCurveInterpolator(cCurveInterpolator* interpolator)
{
    lbl_80624274 = interpolator;
}

extern int lbl_8062427C;
extern int lbl_80624280;
extern const char* lbl_80624284;

// The library's default action state, and the names of them all in one string.
inline void SetActionStates(int unk7C, int defaultState, const char* names)
{
    lbl_8062427C = unk7C;
    lbl_80624280 = defaultState;
    lbl_80624284 = names;
}

extern int lbl_8062428C;
extern int lbl_80624290;
extern int lbl_80624294;
extern int lbl_80624298;
extern int lbl_8062429C;

// How many settings each of the tuning tables (tunables.h) has room for.
inline void SetTuningTableCapacities(int defaults, int primary, int secondary, int fallback, int companion)
{
    lbl_8062428C = defaults;
    lbl_80624290 = primary;
    lbl_80624294 = secondary;
    lbl_80624298 = fallback;
    lbl_8062429C = companion;
}

#endif
