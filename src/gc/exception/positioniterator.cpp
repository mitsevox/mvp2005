// positioniterator.cpp: walks the positions of a defensive lineup. The names are ours.
#include "common/ai/scenes/scene.h"
#include "gc/exception/positioniterator.h"

extern "C" int fn_80081B60(cSceneRoster* game);

// The positions each kind of scene fills.
enum {
    LINEUP_FULL,
    LINEUP_PITCHER,
    LINEUP_BATTERY,
    LINEUP_SHORTSTOP,
    NUM_LINEUPS
};

static cPositionMask sSceneMasks[NUM_LINEUPS] = {
    { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 } },
    { { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 } },
    { { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } }
};

// The positions with and without a designated hitter.
static cPositionMask sLineupMasks[2] = {
    { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 } }
};

static cPositionMask sSetMasks[NUM_POSITION_SETS] = {
    { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 } },
    { { 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 } },
    { { 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1 } },
    { { 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1 } },
    { { 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1 } },
    { { 1, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1 } },
    { { 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1 } }
};

// The position after this one, staying at the end.
static inline int NextPosition(int position)
{
    if (position >= cPositionIterator::END)
        return position;
    return position + 1;
}

// Starts at the first position of the set that the scene fills.
cPositionIterator::cPositionIterator(cScene* scene, ePositionSet set)
{
    mScene = scene;
    mPosition = 0;
    mInScene = &sSceneMasks[LINEUP_FULL];
    mInLineup = &sLineupMasks[0];
    mSet = set;
    mInSet = &sSetMasks[set];
    Restart();
}

// Moves to the next filled position of the set.
cPositionIterator& cPositionIterator::operator++()
{
    if (mPosition != END) {
        mPosition = NextPosition(mPosition);
        SkipEmpty();
    }
    return *this;
}

// Moves on until all three masks use the position.
inline void cPositionIterator::SkipEmpty()
{
    while (!mInScene->mUsed[mPosition] || !mInLineup->mUsed[mPosition] || !mInSet->mUsed[mPosition])
        mPosition = NextPosition(mPosition);
}

// Picks the masks for the scene's mode and lineup rules, then finds the first position.
void cPositionIterator::Restart()
{
    int lineup;
    switch (mScene->mMode) {
    case 0:
    case 12:
        lineup = LINEUP_FULL;
        break;
    case 3:
    case 4:
    case 6:
    case 7:
    case 8:
        lineup = LINEUP_BATTERY;
        break;
    case 9:
        lineup = LINEUP_SHORTSTOP;
        break;
    case 2:
    case 5:
    default:
        lineup = LINEUP_PITCHER;
        break;
    }
    int noHitter = fn_80081B60(mScene->mUnk6F8->mRoster) != 1;
    mInScene = &sSceneMasks[lineup];
    mInLineup = &sLineupMasks[noHitter];
    mInSet = &sSetMasks[mSet];
    SkipEmpty();
}
