// teamside.h: the two clubs of a game, by number. It stands apart from ingamestate.h because
// scriptinput.h needs the numbers alone. The file name is ours.
#ifndef COMMON_DATABASE_INGAMEDATA_TEAMSIDE_H
#define COMMON_DATABASE_INGAMEDATA_TEAMSIDE_H

// The two clubs of a game. The away team bats in the top of an inning.
enum TeamSide {
    TEAM_HOME,
    TEAM_AWAY,
    NUM_TEAM_SIDES
};

// What can stand for a club in place of a TeamSide.
enum eTeamRole {
    TEAM_AT_BAT = 3,
    TEAM_IN_FIELD = 4
};

// The club a side plays against, or the other role.
inline int GetOpponent(int side)
{
    if (side > NUM_TEAM_SIDES)
        return side == TEAM_AT_BAT ? TEAM_IN_FIELD : TEAM_AT_BAT;
    return side == 0;
}

inline TeamSide operator++(TeamSide& side)
{
    side = side < NUM_TEAM_SIDES ? TeamSide(side + 1) : side;
    return side;
}

#endif
