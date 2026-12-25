// positioniterator.h: walks the positions of a defensive lineup. The names are ours.
#ifndef GC_EXCEPTION_POSITIONITERATOR_H
#define GC_EXCEPTION_POSITIONITERATOR_H

class cTPScene;

// The positions a walk visits.
enum ePositionSet {
    POSITIONS_ALL,                   // the nine fielders and the designated hitter
    POSITIONS_FIELDERS,              // the nine fielders
    POSITIONS_BEHIND_PITCHER,        // the nine without the pitcher
    POSITIONS_BEHIND_BATTERY,        // the nine without the pitcher and the catcher
    POSITIONS_INFIELD_AND_BATTERY,   // the pitcher, the catcher and the four infielders
    POSITIONS_INFIELD,               // the four infielders
    POSITIONS_INFIELD_AND_PITCHER,   // the pitcher and the four infielders
    POSITIONS_OUTFIELD,              // the three outfielders
    NUM_POSITION_SETS
};

// Which positions take part, by lineup position. The entry past the designated hitter is the end of
// a walk and always set.
struct cPositionMask {
    int mUsed[11];
};

// Steps through the lineup positions of a set. It skips the ones the scene's mode leaves empty, such
// as everyone but the pitcher in pitching practice, and the designated hitter when nobody bats
// for the pitcher.
class cPositionIterator {
public:
    enum { END = 10 };

    cPositionIterator(cTPScene* scene, ePositionSet set);
    cPositionIterator& operator++();
    int GetPosition() const { return mPosition; }
    // Starts over, with a set of positions.
    void Restart(ePositionSet set)
    {
        mSet = set;
        mPosition = 0;
        Restart();
    }

    cTPScene* mScene;               // 0x00 the scene whose lineup is walked
    ePositionSet mSet;              // 0x04 which positions to visit
    int mPosition;                  // 0x08 the current position, or END
    const cPositionMask* mInScene;  // 0x0C the positions the scene's mode uses
    const cPositionMask* mInLineup; // 0x10 the positions the designated hitter rule uses
    const cPositionMask* mInSet;    // 0x14 the positions of the set

private:
    void Restart();
    void SkipEmpty();
};

#endif
