// playerposition.h: the positions of baseball. The path and the names are ours.
#ifndef COMMON_DATABASE_PLAYERPOSITION_H
#define COMMON_DATABASE_PLAYERPOSITION_H

// Where a player stands, in the scoring order. A lineup uses the first ten; a player's rating can
// also be one of the last four, which cover several positions.
enum PlayerPosition {
    POSITION_PITCHER = 0,
    POSITION_CATCHER = 1,
    POSITION_FIRST_BASE = 2,
    POSITION_SECOND_BASE = 3,
    POSITION_THIRD_BASE = 4,
    POSITION_SHORTSTOP = 5,
    POSITION_LEFT_FIELD = 6,
    POSITION_CENTER_FIELD = 7,
    POSITION_RIGHT_FIELD = 8,
    POSITION_DESIGNATED_HITTER = 9,
    NUM_LINEUP_POSITIONS = 10,
    POSITION_RELIEVER = 10,
    POSITION_OUTFIELD = 11,
    POSITION_INFIELD = 12,
    POSITION_UTILITY = 13,
    NUM_RATED_POSITIONS
};

// The places in the batting order.
enum { NUM_LINEUP_SPOTS = 9 };

#define POSITION_NONE PlayerPosition(-1)

inline PlayerPosition operator++(PlayerPosition& position)
{
    position = position < NUM_LINEUP_POSITIONS ? PlayerPosition(position + 1) : position;
    return position;
}

#endif
