// playertiredness.h: what a tired player loses of a rating. The path and the names are ours.
#ifndef PLAYERTIREDNESS_H
#define PLAYERTIREDNESS_H

enum { NUM_TIREDNESS_STEPS = 6, FIRST_TIRED_FRESHNESS = 60 };

// By tens of freshness, for the ratings of a batter and of a fielder.
static const int gBattingTiredness[NUM_TIREDNESS_STEPS] = {
    10, 7, 5, 3, 2, 1,
};
static const int gFieldingTiredness[NUM_TIREDNESS_STEPS] = {
    3, 2, 2, 1, 1, 0,
};

#endif
